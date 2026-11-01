#pragma once

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

// The palette shared by the menu and the key LEDs.  Each menu option
// carries one of these, shown as a two-letter code on the display, and
// the same colour is what panel 2 lights up while that option is
// highlighted.
typedef enum {
	COL_OFF = 0,
	COL_RED,
	COL_ORANGE,
	COL_YELLOW,
	COL_GREEN,
	COL_CYAN,
	COL_BLUE,
	COL_MAGENTA,
	COL_WHITE,
	COL_COUNT
} ColorId;

// "RD", "OR", "YL", "GN", "CY", "BL", "MG", "WH", or "--" for off
const char*	color_code(ColorId c);

// the full name, for menus that list colours
const char*	color_name(ColorId c);

// 0xRRGGBB at full brightness
uint32_t	color_rgb(ColorId c);

#ifdef __cplusplus
}
#endif
