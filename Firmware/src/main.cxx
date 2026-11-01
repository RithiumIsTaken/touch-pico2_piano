// Touch piano firmware.
//
// PicoSynth (Ray Bellis, GPLv3) is the synthesiser; this file replaces its
// stock main.cxx, which was built around a Pimoroni LCD, serial MIDI and a
// benchmark display.  What is here instead:
//
//   core 1   audio_loop(): drains the MIDI queue into the synth engine and
//            renders 48 kHz stereo to the I2S DAC.  Untouched from upstream
//            apart from the benchmark being removed.
//   core 0   everything else, in one polling loop: the MPR121 touch
//            panels -> MIDI notes, the three buttons, the OLED menu, and
//            the panel 2 key LEDs.  USB MIDI is serviced from a timer.
//
// The only way into the synth is midi_queue, so touch, USB MIDI and the
// menu all talk to it the same way.

#include <cstdio>
#include <cstring>

#include "pico/stdlib.h"
#include "pico/multicore.h"
#include "pico/util/queue.h"
#include "hardware/clocks.h"
#include "hardware/gpio.h"
#include "hardware/irq.h"
#include "hardware/timer.h"
#include "hardware/vreg.h"
#include "tusb.h"
#if __has_include("bsp/board_api.h")
#include "bsp/board_api.h"
#else
#include "bsp/board.h"
#endif

#include "audio.h"
#include "data.h"
#include "dsp.h"
#include "engine.h"
#include "waves.h"
#include "version.h"

#include "colors.h"
#include "config.h"
#include "keys.h"
#include "leds.h"
#include "menu.h"
#include "oled.h"

SynthEngine engine;

static queue_t midi_queue;

//--------------------------------------------------------------------+
// MIDI into the synth
//--------------------------------------------------------------------+

// Everything the synth hears arrives as a 4-byte USB-MIDI style packet:
// [cable/CIN, status, data1, data2].  audio_loop() on core 1 reads bytes
// 1..3.  try_add and never add_blocking: a blocked core 0 stalls the
// keyboard, and dropping one message beats hanging the instrument.
static void send_midi(uint8_t status, uint8_t d1, uint8_t d2)
{
	uint8_t packet[4] = { (uint8_t)(status >> 4), status, d1, d2 };

	queue_try_add(&midi_queue, packet);
}

//--------------------------------------------------------------------+
// Audio Task
//--------------------------------------------------------------------+

int32_t samples[2 * BUFFER_SIZE];

//--------------------------------------------------------------------+
// Output stage
//--------------------------------------------------------------------+

// How far down the accumulator is shifted on its way into the 16-bit
// buffer.  This number is a claim about how voices sum, so it is worth
// stating what the claim is.
//
// One voice at full level contributes (63500 * 32767) >> 16, about
// 31750.  A shift of 6 - divide by 64 - is what it takes for 64 of
// those to fit *in phase*, and that is how this used to be set.  But
// voices are at unrelated phases, so they sum in power rather than
// amplitude: 64 uncorrelated voices reach about 8 times one voice, not
// 64 times.  Budgeting for the coherent case therefore threw away 18 dB
// that no music ever used, and measurement agreed - a 16-channel piece
// with the voice count pinned at 64 peaked at 2100 of 32767, which is
// -24 dB.  Quiet material fell off the bottom entirely.
//
// 3 is sqrt(64), the power-summing case, which puts a busy passage near
// full scale.  The rare coherent peak is what the limiter below is for.
#define OUTPUT_SHIFT	3

// Peak limiter, stereo-linked.
//
// Attack is instantaneous - any sample over the threshold sets the gain
// that exactly meets it, so the output cannot exceed the threshold and
// there is no overshoot to catch.  Release is a slow exponential back
// to unity, which is what keeps it from pumping: gain only ever moves
// quickly downwards, and crawls back up over ~150 ms.
//
// Both channels share one gain.  Limiting them separately would pull
// the image towards whichever side was quieter every time it engaged.
//
// Note this is *not* a voice-count normaliser, and deliberately so.
// Dividing by the number of sounding voices would make adding a note
// quieten every note already playing, which is audible pumping and
// backwards musically - a chord should be louder than a single note.
// The gain here only moves when the output would actually clip.
#define LIMIT_THRESHOLD	32767.0f

// 1 / (tau * Fs), for tau = 150 ms
#define LIMIT_RELEASE	(1.0f / (0.150f * SAMPLE_RATE))

static float limiter_gain = 1.0f;


void audio_task(void)
{
	// clear accumulation buffer
	memset(samples, 0, sizeof(samples));

	// get samples from the synth engine
	engine.update(samples, BUFFER_SIZE);

	// audio_take never blocks - on core 1 it must not, and asking the
	// I2S backend to block once cost a whole boot hang.  polling sees
	// exactly the same buffers come back, and this core has nothing
	// else it should be doing while it waits
	int16_t *out;
	while (!(out = audio_take())) {
		tight_loop_contents();
	}

	// a sample pair at a time, so that the limiter sees the louder of
	// the two channels and applies one gain to both
	float gain = limiter_gain;

	for (auto i = 0U; i < BUFFER_SIZE; ++i) {
		int32_t l = samples[2 * i]     >> OUTPUT_SHIFT;
		int32_t r = samples[2 * i + 1] >> OUTPUT_SHIFT;

		int32_t al = l < 0 ? -l : l;
		int32_t ar = r < 0 ? -r : r;
		int32_t peak = al > ar ? al : ar;

		// instantaneous attack: take the gain that exactly meets the
		// threshold, and only ever downwards
		if (peak > LIMIT_THRESHOLD) {
			float need = LIMIT_THRESHOLD / (float)peak;
			if (need < gain) {
				gain = need;
			}
		}

		// clamped as well as limited: the limiter holds the signal at
		// the threshold, so this only catches the rounding, but the
		// accumulator can reach 2^18 and wrapping would invert the
		// waveform rather than flatten it
		out[2 * i]     = clamp16(to_int(l * gain));
		out[2 * i + 1] = clamp16(to_int(r * gain));

		// and crawl back towards unity
		gain += (1.0f - gain) * LIMIT_RELEASE;
	}

	limiter_gain = gain;

	audio_give();
}

// FPSCR is per core, and the filter runs entirely on this one.
// flush-to-zero costs nothing to set and takes denormals off the
// table: they are slower than normal operands on this FPU, and the
// filter's state is what would reach them.  in practice the
// oscillator feeding it never goes silent while a voice exists, so
// this is insurance rather than a fix for anything observed
static void fpu_flush_to_zero(void)
{
	uint32_t fpscr;

	__asm volatile ("vmrs %0, fpscr" : "=r" (fpscr));
	fpscr |= (1u << 24);				// FZ
	__asm volatile ("vmsr fpscr, %0" :: "r" (fpscr));
}

void audio_loop(void)
{
	fpu_flush_to_zero();

	while (true) {
		uint8_t msg[4];
		while (queue_try_remove(&midi_queue, msg)) {
			engine.midi_in(msg[1], msg[2], msg[3]);
		}
		audio_task();
	}
}

//--------------------------------------------------------------------+
// USB service
//--------------------------------------------------------------------+

// tud_task() runs from a timer, not from the main loop.
//
// The main loop does blocking bus work - an OLED page is about 3 ms of
// I2C, a changed LED frame about 1 ms of PIO feeding, and a wedged I2C
// bus can eat a timeout - and USB wants to be serviced every few hundred
// microseconds.  Servicing it from a timer decouples the two.  Nothing
// in the path needs thread context: process_packet() only does a
// non-blocking queue add.
//
// Priority sits *below* USBCTRL_IRQ's 0x80, so the USB interrupt can
// still preempt this and post the completions it is draining.
#define USB_PUMP_US		250

static void usb_pump_cb(uint alarm)
{
	tud_task();

	// re-armed from the end, so a long tud_task() cannot re-enter itself
	hardware_alarm_set_target(alarm, delayed_by_us(get_absolute_time(), USB_PUMP_US));
}

static void usb_pump_init(void)
{
	int alarm = hardware_alarm_claim_unused(true);

	hardware_alarm_set_callback(alarm, usb_pump_cb);
	irq_set_priority(timer_hardware_alarm_get_irq_num(timer_hw, alarm), 0xc0);
	hardware_alarm_set_target(alarm, delayed_by_us(get_absolute_time(), USB_PUMP_US));
}


//--------------------------------------------------------------------+
// USB MIDI in (kept from upstream: handy for testing with a DAW)
//--------------------------------------------------------------------+

static void process_packet(uint8_t *packet)
{
	uint8_t cable = packet[0] & 0xf0;
	if (cable != 0) return;

	queue_try_add(&midi_queue, packet);
}

//--------------------------------------------------------------------+
// USB MIDI RX task
//--------------------------------------------------------------------+

void tud_midi_rx_cb(uint8_t itf)
{
	uint8_t packet[4];

	while (tud_midi_n_available(itf, 0) >= 4) {
		if (tud_midi_n_packet_read(itf, packet)) {
			process_packet(packet);
		}
	}
}


//--------------------------------------------------------------------+
// Touch keys -> notes
//--------------------------------------------------------------------+

#define MIDI_CHANNEL	0

static void note_event(uint8_t note, bool down)
{
	uint8_t first_menu_note = LOWEST_NOTE + LED_PANEL * KEYS_PER_PANEL;
	if (note >= first_menu_note && note < first_menu_note + KEYS_PER_PANEL &&
			menu_key_event((uint8_t)(note - first_menu_note), down)) {
		return;
	}

	// a capacitive pad has no velocity, so every note is the same
	send_midi((down ? 0x90 : 0x80) | MIDI_CHANNEL, note, down ? DEFAULT_VELOCITY : 0);
}

//--------------------------------------------------------------------+
// Settings -> synth
//--------------------------------------------------------------------+

static void apply_sound(void)
{
	const Settings* s = menu_settings();

	send_midi(0xc0 | MIDI_CHANNEL, menu_sound_program(s->sound), 0);
}

static void apply_volume(void)
{
	const Settings* s = menu_settings();

	// mute is a channel volume of zero rather than a stopped engine, so
	// notes keep running and unmuting is instant
	uint8_t v = s->muted ? 0 : (uint8_t)((s->volume * 127 + 5) / 10);

	send_midi(0xb0 | MIDI_CHANNEL, 7, v);
}

static void on_settings_changed(uint8_t what)
{
	if (what & CHG_SOUND) apply_sound();
	if (what & (CHG_VOLUME | CHG_MUTE)) apply_volume();

	// CHG_LIGHTS needs nothing here: update_leds() reads the settings
	// on every pass of the main loop
}

// REFRESH in play mode.  The display shares I2C0 with the left panels, so
// whatever wedged one has probably wedged the other: bring the OLED back
// up as well, and redraw it
static void reset_i2c(void)
{
	keys_reset(note_event);
	oled_init();
	menu_set_panels(keys_panel_mask());
	menu_redraw();
}

//--------------------------------------------------------------------+
// Buttons
//--------------------------------------------------------------------+

// A press is reported when the button is released, as short, or once
// held past LONG_PRESS_MS, as long - so a long press never also fires a
// short one.
#define DEBOUNCE_MS		20
#define LONG_PRESS_MS	600

struct ButtonState {
	uint		pin;
	bool		raw;			// last sample, true = pressed
	bool		stable;			// debounced state
	bool		long_sent;
	uint32_t	changed_ms;		// when raw last changed
	uint32_t	pressed_ms;		// when stable went true
};

static ButtonState buttons[BTN_COUNT] = {
	{ PIN_BTN_MENU },
	{ PIN_BTN_REFRESH },
	{ PIN_BTN_AUDIO },
};

static void buttons_init(void)
{
	for (auto& b : buttons) {
		gpio_init(b.pin);
		gpio_set_dir(b.pin, GPIO_IN);
		gpio_pull_up(b.pin);
	}
}

static void buttons_poll(uint32_t now)
{
	for (int i = 0; i < BTN_COUNT; ++i) {
		ButtonState& b = buttons[i];
		bool raw = !gpio_get(b.pin);			// wired to GND

		if (raw != b.raw) {
			b.raw = raw;
			b.changed_ms = now;
		} else if (raw != b.stable && now - b.changed_ms >= DEBOUNCE_MS) {
			b.stable = raw;

			if (raw) {
				b.pressed_ms = now;
				b.long_sent = false;
			} else if (!b.long_sent) {
				menu_button((Button)i, PRESS_SHORT);
			}
		}

		if (b.stable && !b.long_sent && now - b.pressed_ms >= LONG_PRESS_MS) {
			b.long_sent = true;
			menu_button((Button)i, PRESS_LONG);
		}
	}
}

//--------------------------------------------------------------------+
// Panel 2 LEDs
//--------------------------------------------------------------------+

// Only panel 2 (C2..B3) has LEDs driven for now.  LED k sits under key k.
//
//   key down            its mapped menu color, or the play-mode key color
//   menu open           mapped LEDs use their configured colors; unmapped
//                       LEDs preview the highlighted option
//   idle, glow on       every LED shows the key colour very dimly, so the
//                       panel reads as a keyboard in the dark
static void update_leds(void)
{
	const Settings* s = menu_settings();
	uint8_t scale = menu_led_scale();

	uint32_t key_rgb = color_rgb(menu_key_color());
	uint32_t down = keys_down(LED_PANEL);

	uint32_t preview = leds_scale(color_rgb(menu_led_preview()), scale / 2);
	uint32_t idle = s->idle_glow ? leds_scale(key_rgb, scale / 6) : 0;
	uint32_t lit = leds_scale(key_rgb, scale);

	for (unsigned k = 0; k < LED_COUNT; ++k) {
		unsigned led = LED_REVERSED ? (LED_COUNT - 1 - k) : k;
		uint32_t base = menu_active() ? preview : idle;
		uint32_t pressed = lit;

		if (menu_key_is_mapped((uint8_t)k)) {
			uint32_t mapped = color_rgb(menu_key_led_color((uint8_t)k));
			base = leds_scale(mapped, scale / 2);
			pressed = leds_scale(mapped, scale);
		}

		leds_set(led, ((down >> k) & 1) ? pressed : base);
	}

	leds_show();
}

//--------------------------------------------------------------------+
// Program startup
//--------------------------------------------------------------------+

int main()
{
	stdio_init_all();

	// the lookup tables are computed rather than baked in, so this has
	// to happen before anything reads one
	tables_init();
	waves_init();
	engine.init();

	printf("Touch piano, PicoSynth %s\n", GIT_VERSION);

	vreg_set_voltage(VREG_VOLTAGE_1_30);
	sleep_ms(1);

	// asked for, not required: if the 250 MHz overclock cannot be had the
	// synth still runs, with less headroom for voices
	if (!set_sys_clock_khz(250000, false)) {
		printf("clock: set_sys_clock_khz(250000) failed, still at %lu Hz\n",
			(unsigned long)clock_get_hz(clk_sys));
	}

	board_init();
	audio_init();

	// the buses come up after the clock is final, since their baud rate
	// is divided down from it, and before the OLED, which is on I2C0
	keys_bus_init();
	bool have_oled = oled_init();
	keys_init();
	leds_init();
	buttons_init();

	printf("oled: %s, panels: 0x%x\n", have_oled ? "found" : "NOT FOUND", keys_panel_mask());

	MenuHooks hooks = { on_settings_changed, reset_i2c };
	menu_init(&hooks);
	menu_set_panels(keys_panel_mask());

	tusb_init();
	queue_init(&midi_queue, 4, 64);

	// after tusb_init(), and after the queue it feeds
	usb_pump_init();

	multicore_launch_core1(audio_loop);

	// tell the engine what the menu says, so the first note already
	// plays the chosen sound at the chosen volume
	apply_sound();
	apply_volume();

	uint32_t oled_retry_ms = 0;

	while (true) {
		uint32_t now = to_ms_since_boot(get_absolute_time());

		// touches first, so a pad is never waiting behind the display
		keys_scan(note_event);

		buttons_poll(now);
		menu_set_panels(keys_panel_mask());
		menu_render();
		update_leds();

		// One page (~3 ms) per pass, and only while no touch is pending:
		// the IRQ line is shared by every MPR121 and low means one of them
		// has news.  A failed flush backs off, because each attempt on a
		// dead bus costs a timeout that the keyboard would feel
		if (oled_dirty() && now >= oled_retry_ms && gpio_get(PIN_PANEL_IRQ)) {
			if (!oled_flush_step()) oled_retry_ms = now + 500;
		}

		sleep_us(200);
	}
}
