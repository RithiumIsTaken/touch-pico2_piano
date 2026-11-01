#pragma once

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

// 128x64 monochrome OLED (SSD1306, or SH1106 via OLED_COLUMN_OFFSET) on
// I2C.  Drawing goes into a RAM framebuffer; nothing touches the bus
// until oled_flush_step() is called.
//
// The display shares I2C0 with the left-hand MPR121s, so the flush is
// deliberately non-blocking in spirit: one 128-byte page (about 3 ms at
// 400 kHz) per call, only for pages that changed.  A whole-frame blast is
// 26 ms, which is long enough to make a touch feel late.

#define OLED_W		128
#define OLED_H		64
#define OLED_PAGES	(OLED_H / 8)

// Probes and configures the controller.  The I2C bus must already be
// initialised.  Returns false (and every later call becomes a no-op on
// the bus) if nothing answers, so a missing display never stops the synth
bool	oled_init(void);
bool	oled_present(void);

void	oled_set_contrast(uint8_t contrast);

// framebuffer drawing -------------------------------------------------

void	oled_clear(void);
void	oled_pixel(int x, int y, bool on);
void	oled_fill_rect(int x, int y, int w, int h, bool on);
void	oled_rect(int x, int y, int w, int h, bool on);		// 1 px outline
void	oled_hline(int x, int y, int w, bool on);
void	oled_line(int x0, int y0, int x1, int y1, bool on);

// 5x7 font, 1 px gap between glyphs; scale multiplies both.  Draws
// white on black, or black on white when inverse is set (the caller
// fills the background, so inverse text sits on a filled bar).
// Returns the x just past the last glyph
int		oled_text(int x, int y, const char* s, int scale, bool inverse);
int		oled_text_width(const char* s, int scale);

// bus -----------------------------------------------------------------

// Call after drawing a frame.  Compares the framebuffer with what the
// display was last sent and marks only the pages that differ, so a
// redraw that comes out identical costs no bus time
void	oled_commit(void);

// true if any page still has to be sent
bool	oled_dirty(void);

// sends at most one changed page.  Returns true if it sent one
bool	oled_flush_step(void);

// read-only view of the framebuffer, [page][column], bit 0 = top row of
// the page.  Used by the host-side layout test
const uint8_t*	oled_framebuffer(void);

#ifdef __cplusplus
}
#endif
