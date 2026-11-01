#include "leds.h"

#include <string.h>

#include "hardware/pio.h"
#include "pico/stdlib.h"

#include "config.h"
#include "ws2812.pio.h"

// pio1: the I2S audio output owns pio0
#define LED_PIO		pio1

static int			sm = -1;
static uint32_t		frame[LED_COUNT];		// 0xRRGGBB
static uint32_t		sent[LED_COUNT];
static bool			sent_valid;
static absolute_time_t	latch_until;

void leds_init(void)
{
	uint offset = pio_add_program(LED_PIO, &ws2812_program);
	sm = pio_claim_unused_sm(LED_PIO, true);

	ws2812_program_init(LED_PIO, sm, offset, PIN_LED0, 800000);

	memset(frame, 0, sizeof(frame));
	sent_valid = false;
	latch_until = get_absolute_time();

	leds_show();
}

void leds_set(unsigned i, uint32_t rgb)
{
	if (i < LED_COUNT) frame[i] = rgb;
}

uint32_t leds_scale(uint32_t rgb, uint8_t scale)
{
	uint32_t r = (rgb >> 16) & 0xff;
	uint32_t g = (rgb >> 8) & 0xff;
	uint32_t b = rgb & 0xff;

	r = r * scale / 255;
	g = g * scale / 255;
	b = b * scale / 255;

	return (r << 16) | (g << 8) | b;
}

void leds_show(void)
{
	if (sent_valid && memcmp(frame, sent, sizeof(frame)) == 0) return;

	// the previous frame has to have been latched before new data starts,
	// or the strip takes the two as one long frame
	sleep_until(latch_until);

	for (unsigned i = 0; i < LED_COUNT; ++i) {
		uint32_t rgb = frame[i];
		uint32_t r = (rgb >> 16) & 0xff;
		uint32_t g = (rgb >> 8) & 0xff;
		uint32_t b = rgb & 0xff;

		// WS2812 wants green first; the state machine shifts out the top
		// 24 bits of the word
		pio_sm_put_blocking(LED_PIO, sm, ((g << 16) | (r << 8) | b) << 8u);
	}

	memcpy(sent, frame, sizeof(frame));
	sent_valid = true;

	// reset/latch time is 50 us on a WS2812B, 280 us on the older
	// parts; the longer figure costs nothing here
	latch_until = delayed_by_us(get_absolute_time(), 300);
}
