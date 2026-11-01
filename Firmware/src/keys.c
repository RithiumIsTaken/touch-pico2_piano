#include "keys.h"

#include "hardware/gpio.h"
#include "hardware/i2c.h"
#include "pico/stdlib.h"

#include "config.h"

//--------------------------------------------------------------------+
// MPR121 registers (datasheet table 3)
//--------------------------------------------------------------------+

#define MPR_TOUCH_STATUS	0x00		// 2 bytes: bits 0..11 electrodes, bit 15 over-current
#define MPR_MHD_R			0x2b		// baseline filter block, 0x2b..0x35
#define MPR_TOUCH_TH(e)		(0x41 + 2 * (e))
#define MPR_RELEASE_TH(e)	(0x42 + 2 * (e))
#define MPR_DEBOUNCE		0x5b
#define MPR_CONFIG1			0x5c
#define MPR_CONFIG2			0x5d
#define MPR_ECR				0x5e		// electrode configuration
#define MPR_SOFT_RESET		0x80

#define MPR_OVERCURRENT		0x8000
#define MPR_ELECTRODES		0x0fff

// a bus transaction that takes longer than this is a stuck bus
#define I2C_TIMEOUT_US		3000

// with the shared IRQ idle, still look every so often: a missed edge
// should cost a few tens of ms, not a stuck note
#define FALLBACK_POLL_MS	25

typedef struct {
	bool		present;
	uint16_t	touched;
} Chip;

static Chip			chip[NUM_PANELS][2];
static uint32_t		held[NUM_PANELS];
static uint8_t		panel_mask;
static uint32_t		last_poll_ms;

static const uint8_t electrode_key[KEYS_PER_CHIP] = ELECTRODE_TO_KEY;

//--------------------------------------------------------------------+
// Bus helpers
//--------------------------------------------------------------------+

static bool reg_write(i2c_inst_t* bus, uint8_t addr, uint8_t reg, uint8_t val)
{
	uint8_t b[2] = { reg, val };

	return i2c_write_timeout_us(bus, addr, b, 2, false, I2C_TIMEOUT_US) == 2;
}

static bool reg_read(i2c_inst_t* bus, uint8_t addr, uint8_t reg, uint8_t* out, size_t n)
{
	// repeated start between the register write and the read, as the
	// MPR121 expects
	if (i2c_write_timeout_us(bus, addr, &reg, 1, true, I2C_TIMEOUT_US) != 1) return false;

	return i2c_read_timeout_us(bus, addr, out, n, false, I2C_TIMEOUT_US) == (int)n;
}

static void bus_pins(uint sda, uint scl)
{
	gpio_set_function(sda, GPIO_FUNC_I2C);
	gpio_set_function(scl, GPIO_FUNC_I2C);
	gpio_pull_up(sda);
	gpio_pull_up(scl);
}

void keys_bus_init(void)
{
	i2c_init(i2c0, I2C_BAUD);
	bus_pins(PIN_I2C0_SDA, PIN_I2C0_SCL);

	i2c_init(i2c1, I2C_BAUD);
	bus_pins(PIN_I2C1_SDA, PIN_I2C1_SCL);

	gpio_init(PIN_PANEL_IRQ);
	gpio_set_dir(PIN_PANEL_IRQ, GPIO_IN);
	gpio_pull_up(PIN_PANEL_IRQ);
}

// A slave that lost count of clocks mid-byte can hold SDA low for good.
// Nine clock pulses on SCL walk it to the end of whatever byte it
// thinks it is sending and release the line
static void bus_clear(uint sda, uint scl)
{
	gpio_init(sda);
	gpio_set_dir(sda, GPIO_IN);
	gpio_pull_up(sda);

	gpio_init(scl);
	gpio_set_dir(scl, GPIO_OUT);
	gpio_put(scl, 1);

	for (int i = 0; i < 9; ++i) {
		gpio_put(scl, 0);
		sleep_us(5);
		gpio_put(scl, 1);
		sleep_us(5);
		if (gpio_get(sda)) break;
	}

	// a STOP, so every slave is idle: SDA low then high while SCL is high
	gpio_set_dir(sda, GPIO_OUT);
	gpio_put(sda, 0);
	sleep_us(5);
	gpio_put(sda, 1);
	sleep_us(5);
}

//--------------------------------------------------------------------+
// MPR121 setup
//--------------------------------------------------------------------+

static bool mpr_setup(i2c_inst_t* bus, uint8_t addr)
{
	if (!reg_write(bus, addr, MPR_SOFT_RESET, 0x63)) return false;
	sleep_ms(2);

	// CONFIG2 reads back 0x24 after a reset on a real MPR121; anything
	// else at this address is not one
	uint8_t v;
	if (!reg_read(bus, addr, MPR_CONFIG2, &v, 1) || v != 0x24) return false;

	// thresholds and filters can only be written in stop mode
	bool ok = reg_write(bus, addr, MPR_ECR, 0x00);

	for (int e = 0; e < KEYS_PER_CHIP; ++e) {
		ok = ok && reg_write(bus, addr, MPR_TOUCH_TH(e), MPR_TOUCH_THRESH);
		ok = ok && reg_write(bus, addr, MPR_RELEASE_TH(e), MPR_RELEASE_THRESH);
	}

	// baseline filtering, the values Adafruit's library settles on:
	// rising MHD NHD NCL FDL, falling MHD NHD NCL FDL, touched NHD NCL FDL
	static const uint8_t filter[11] = {
		0x01, 0x01, 0x0e, 0x00,
		0x01, 0x05, 0x01, 0x00,
		0x00, 0x00, 0x00
	};
	for (int i = 0; i < 11; ++i) {
		ok = ok && reg_write(bus, addr, MPR_MHD_R + i, filter[i]);
	}

	ok = ok && reg_write(bus, addr, MPR_DEBOUNCE, 0x11);	// 1 sample each way
	ok = ok && reg_write(bus, addr, MPR_CONFIG1, 0x10);		// 16 uA charge current
	ok = ok && reg_write(bus, addr, MPR_CONFIG2, 0x20);		// 0.5 us charge time, 1 ms period

	// run: baseline tracking on, 12 electrodes enabled
	ok = ok && reg_write(bus, addr, MPR_ECR, 0x8f);

	return ok;
}

//--------------------------------------------------------------------+
// Keys
//--------------------------------------------------------------------+

static uint8_t note_of(uint8_t panel, uint8_t chip_idx, uint8_t electrode)
{
	return LOWEST_NOTE + panel * KEYS_PER_PANEL + chip_idx * KEYS_PER_CHIP
			+ electrode_key[electrode];
}

static void update_mask(void)
{
	panel_mask = 0;

	for (int p = 0; p < NUM_PANELS; ++p) {
		if (chip[p][0].present || chip[p][1].present) panel_mask |= 1u << p;
	}
}

void keys_init(void)
{
	for (int p = 0; p < NUM_PANELS; ++p) {
		for (int c = 0; c < 2; ++c) {
			chip[p][c].touched = 0;
			chip[p][c].present = mpr_setup(PANEL_BUS(p), MPR_ADDR(p, c));
		}
		held[p] = 0;
	}

	update_mask();
}

uint8_t keys_panel_mask(void)
{
	return panel_mask;
}

uint32_t keys_down(uint8_t panel)
{
	return panel < NUM_PANELS ? held[panel] : 0;
}

// applies a new touch word for one chip, reporting each edge
static void apply(uint8_t p, uint8_t c, uint16_t now, key_event_fn cb)
{
	uint16_t diff = (chip[p][c].touched ^ now) & MPR_ELECTRODES;
	chip[p][c].touched = now;

	for (uint8_t e = 0; e < KEYS_PER_CHIP; ++e) {
		if (!((diff >> e) & 1)) continue;

		bool down = (now >> e) & 1;
		uint32_t bit = 1u << (c * KEYS_PER_CHIP + electrode_key[e]);

		if (down) held[p] |= bit; else held[p] &= ~bit;

		if (cb) cb(note_of(p, c, e), down);
	}
}

void keys_scan(key_event_fn cb)
{
	uint32_t now = to_ms_since_boot(get_absolute_time());
	bool irq = !gpio_get(PIN_PANEL_IRQ);

	if (!irq && (now - last_poll_ms) < FALLBACK_POLL_MS) return;
	last_poll_ms = now;

	for (uint8_t p = 0; p < NUM_PANELS; ++p) {
		for (uint8_t c = 0; c < 2; ++c) {
			if (!chip[p][c].present) continue;

			uint8_t b[2];
			if (!reg_read(PANEL_BUS(p), MPR_ADDR(p, c), MPR_TOUCH_STATUS, b, 2)) {
				// unplugged or wedged: let go of its keys and mark it
				// absent.  REFRESH brings it back
				apply(p, c, 0, cb);
				chip[p][c].present = false;
				update_mask();
				continue;
			}

			uint16_t v = (uint16_t)(b[0] | (b[1] << 8));

			if (v & MPR_OVERCURRENT) {
				// the chip tripped its charge-current protection; the
				// touch word is meaningless until it is reconfigured
				apply(p, c, 0, cb);
				chip[p][c].present = mpr_setup(PANEL_BUS(p), MPR_ADDR(p, c));
				update_mask();
				continue;
			}

			apply(p, c, v, cb);
		}
	}
}

void keys_reset(key_event_fn cb)
{
	// nothing may stay down across a reset
	for (uint8_t p = 0; p < NUM_PANELS; ++p) {
		for (uint8_t c = 0; c < 2; ++c) apply(p, c, 0, cb);
	}

	i2c_deinit(i2c0);
	i2c_deinit(i2c1);

	bus_clear(PIN_I2C0_SDA, PIN_I2C0_SCL);
	bus_clear(PIN_I2C1_SDA, PIN_I2C1_SCL);

	keys_bus_init();
	keys_init();
}
