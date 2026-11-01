// Host-side layout test: runs the real menu.c / oled.c against a fake bus
// and dumps each screen as a raw 128x64 bitmap (one byte per pixel) so
// tools/host_render.py can turn them into a contact sheet.
//
//   gcc -DOLED_HOST_TEST -I src tools/host_render.c src/menu.c src/menu_config.c src/oled.c src/colors.c -o /tmp/host_render

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "menu.h"
#include "oled.h"

static unsigned changes;
static void on_change(uint8_t what) { changes |= what; }
static unsigned resets;
static void on_reset(void) { ++resets; }

static void dump(const char* label)
{
	menu_render();

	const uint8_t* fb = oled_framebuffer();
	printf("%s\n", label);

	for (int y = 0; y < OLED_H; ++y) {
		for (int x = 0; x < OLED_W; ++x) {
			putchar((fb[(y >> 3) * OLED_W + x] >> (y & 7)) & 1 ? '#' : '.');
		}
		putchar('\n');
	}
}

#define S(b)	menu_button(b, PRESS_SHORT)
#define L(b)	menu_button(b, PRESS_LONG)

int main(void)
{
	MenuHooks h = { on_change, on_reset };
	oled_init();
	menu_init(&h);
	menu_set_panels(0x02);					// only panel 2 connected

	dump("play");

	S(BTN_MENU);							// open
	dump("main");

	S(BTN_MENU); S(BTN_MENU);				// -> Lights
	dump("main-lights");

	S(BTN_REFRESH);							// enter Lights
	dump("lights");
	S(BTN_REFRESH);							// edit brightness
	S(BTN_MENU); S(BTN_MENU);				// 4 -> 6
	dump("lights-edit");
	S(BTN_REFRESH);							// done
	S(BTN_MENU); S(BTN_MENU);				// -> Key color
	S(BTN_REFRESH);							// enter color list
	dump("colors");
	for (int i = 0; i < 6; ++i) S(BTN_MENU);	// scroll down to Blue
	dump("colors-scrolled");
	S(BTN_REFRESH);							// pick Blue
	L(BTN_REFRESH); L(BTN_REFRESH);			// back to main
	S(BTN_AUDIO);							// up
	dump("back-main");

	S(BTN_MENU); S(BTN_MENU);				// Volume -> Lights -> Panels
	S(BTN_REFRESH);
	dump("panels");
	S(BTN_MENU);							// leaves page
	L(BTN_MENU);							// close menu
	S(BTN_AUDIO);							// mute
	dump("play-muted");

	fprintf(stderr, "changes=0x%x resets=%u active=%d\n", changes, resets, menu_active());
	return 0;
}
