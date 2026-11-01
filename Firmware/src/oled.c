#include "oled.h"

#include <string.h>

#include "config.h"
#include "font5x7.h"

#ifndef OLED_HOST_TEST
#include "hardware/i2c.h"
#include "pico/time.h"
#endif

//--------------------------------------------------------------------+
// Framebuffer
//--------------------------------------------------------------------+

static uint8_t	fb[OLED_PAGES][OLED_W];			// what the caller has drawn
static uint8_t	sent[OLED_PAGES][OLED_W];		// what the display last received
static uint8_t	dirty_pages;			// bit n set = page n needs sending
static bool		present;

const uint8_t* oled_framebuffer(void)
{
	return &fb[0][0];
}

void oled_clear(void)
{
	memset(fb, 0, sizeof(fb));
}

void oled_commit(void)
{
	for (int page = 0; page < OLED_PAGES; ++page) {
		if (memcmp(fb[page], sent[page], OLED_W) != 0) {
			dirty_pages |= 1u << page;
		}
	}
}

void oled_pixel(int x, int y, bool on)
{
	if (x < 0 || x >= OLED_W || y < 0 || y >= OLED_H) return;

	uint8_t mask = 1u << (y & 7);
	uint8_t* b = &fb[y >> 3][x];

	if (on) {
		*b |= mask;
	} else {
		*b &= ~mask;
	}
}

void oled_fill_rect(int x, int y, int w, int h, bool on)
{
	for (int j = 0; j < h; ++j) {
		for (int i = 0; i < w; ++i) {
			oled_pixel(x + i, y + j, on);
		}
	}
}

void oled_hline(int x, int y, int w, bool on)
{
	for (int i = 0; i < w; ++i) {
		oled_pixel(x + i, y, on);
	}
}

void oled_line(int x0, int y0, int x1, int y1, bool on)
{
	int dx = x1 > x0 ? x1 - x0 : x0 - x1;
	int sx = x0 < x1 ? 1 : -1;
	int dy = y1 > y0 ? y0 - y1 : y1 - y0;
	int sy = y0 < y1 ? 1 : -1;
	int error = dx + dy;

	for (;;) {
		oled_pixel(x0, y0, on);
		if (x0 == x1 && y0 == y1) break;
		int twice = 2 * error;
		if (twice >= dy) {
			error += dy;
			x0 += sx;
		}
		if (twice <= dx) {
			error += dx;
			y0 += sy;
		}
	}
}

void oled_rect(int x, int y, int w, int h, bool on)
{
	if (w < 2 || h < 2) return;

	oled_hline(x, y, w, on);
	oled_hline(x, y + h - 1, w, on);
	for (int j = 1; j < h - 1; ++j) {
		oled_pixel(x, y + j, on);
		oled_pixel(x + w - 1, y + j, on);
	}
}

int oled_text_width(const char* s, int scale)
{
	int n = (int)strlen(s);

	return n ? (n * (FONT_W + 1) - 1) * scale : 0;
}

int oled_text(int x, int y, const char* s, int scale, bool inverse)
{
	for (; *s; ++s) {
		unsigned c = (unsigned char)*s;
		if (c < FONT_FIRST || c > FONT_LAST) c = '?';

		const uint8_t* g = &font5x7[(c - FONT_FIRST) * FONT_W];

		for (int col = 0; col < FONT_W; ++col) {
			for (int row = 0; row < FONT_H; ++row) {
				bool on = (g[col] >> row) & 1;

				// a clear pixel is left alone rather than erased, so text
				// can be laid over a bar the caller has already filled
				if (!on) continue;

				for (int dy = 0; dy < scale; ++dy) {
					for (int dx = 0; dx < scale; ++dx) {
						oled_pixel(x + col * scale + dx, y + row * scale + dy, !inverse);
					}
				}
			}
		}

		x += (FONT_W + 1) * scale;
	}

	return x;
}

//--------------------------------------------------------------------+
// Bus
//--------------------------------------------------------------------+

bool oled_present(void)
{
	return present;
}

bool oled_dirty(void)
{
	return present && dirty_pages;
}

#ifndef OLED_HOST_TEST

// long enough for a page at 100 kHz, short enough that a dead bus does
// not stall the keyboard for more than a moment
#define OLED_TIMEOUT_US		20000

static uint8_t	next_page;				// round-robin, so no page starves

static bool send(const uint8_t* buf, size_t len)
{
	int r = i2c_write_timeout_us(OLED_I2C, OLED_ADDR, buf, len, false, OLED_TIMEOUT_US);

	return r == (int)len;
}

static bool command(uint8_t c)
{
	uint8_t b[2] = { 0x00, c };			// 0x00 = Co=0, D/C#=0: command

	return send(b, 2);
}

static bool command2(uint8_t c, uint8_t arg)
{
	return command(c) && command(arg);
}

bool oled_init(void)
{
	present = false;

	// the first byte decides whether anything is there at all
	if (!command(0xae)) return false;			// display off

	bool ok =
		command2(0xd5, 0x80) &&					// clock divide / oscillator
		command2(0xa8, OLED_H - 1) &&			// multiplex ratio
		command2(0xd3, 0x00) &&					// display offset
		command(0x40) &&						// start line 0
		command2(0x8d, 0x14) &&					// charge pump on (internal Vcc)
		command2(0x20, 0x02) &&					// page addressing mode
#if OLED_FLIP
		command(0xa0) &&						// segment remap: normal
		command(0xc0) &&						// COM scan: normal
#else
		command(0xa1) &&						// segment remap: mirrored
		command(0xc8) &&						// COM scan: reversed
#endif
		command2(0xda, 0x12) &&					// COM pins for 128x64
		command2(0x81, 0xcf) &&					// contrast
		command2(0xd9, 0xf1) &&					// pre-charge
		command2(0xdb, 0x40) &&					// Vcomh
		command(0xa4) &&						// follow RAM, not all-on
		command(0xa6) &&						// normal, not inverted
		command(0x2e) &&						// scrolling off
		command(0xaf);							// display on

	present = ok;

	// what the display is showing right now is unknown, so make the
	// shadow differ from any frame and send everything once
	oled_clear();
	memset(sent, 0xff, sizeof(sent));
	dirty_pages = (1u << OLED_PAGES) - 1;

	return ok;
}

void oled_set_contrast(uint8_t contrast)
{
	if (present) command2(0x81, contrast);
}

bool oled_flush_step(void)
{
	if (!oled_dirty()) return false;

	// next dirty page at or after next_page
	for (int n = 0; n < OLED_PAGES; ++n) {
		uint8_t page = (next_page + n) % OLED_PAGES;
		if (!(dirty_pages & (1u << page))) continue;

		// one transaction: set page + column, then the data.  Control
		// byte 0x40 (D/C# = 1) precedes the pixel bytes.  The column
		// commands go in their own write because a command stream and
		// a data stream cannot share a control byte
		uint8_t col = OLED_COLUMN_OFFSET;
		uint8_t setup[4] = {
			0x00,
			(uint8_t)(0xb0 | page),
			(uint8_t)(col & 0x0f),
			(uint8_t)(0x10 | (col >> 4)),
		};

		uint8_t data[1 + OLED_W];
		data[0] = 0x40;
		memcpy(&data[1], fb[page], OLED_W);

		if (!send(setup, sizeof(setup)) || !send(data, sizeof(data))) {
			// the bus is wedged or the display was unplugged.  Keep the
			// page dirty so a later flush retries; the caller's I2C
			// reset (REFRESH button) is what recovers it
			return false;
		}

		memcpy(sent[page], fb[page], OLED_W);
		dirty_pages &= ~(1u << page);
		next_page = (page + 1) % OLED_PAGES;

		return true;
	}

	return false;
}

#else  // OLED_HOST_TEST: framebuffer only, no bus

bool oled_init(void)					{ present = true; oled_clear(); return true; }
void oled_set_contrast(uint8_t c)		{ (void)c; }
bool oled_flush_step(void)				{ dirty_pages = 0; return false; }

#endif
