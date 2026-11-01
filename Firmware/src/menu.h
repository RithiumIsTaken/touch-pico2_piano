#pragma once

#include <stdbool.h>
#include <stdint.h>

#include "colors.h"

#ifdef __cplusplus
extern "C" {
#endif

// Menu and status screens for the OLED, driven by the three front-panel
// buttons.
//
// Screen layout, 128x64:
//   y  0..15   title bar - the name of the current menu, inverted
//   y 16..63   options   - four 12 px rows, each starting with a boxed
//                          two-letter colour code ("RD", "GN" ...) and
//                          then the option name; values sit on the right
//
// The colour code is the colour that option stands for. While the menu
// is open, mapped keys use their configured LED colors and other keys
// preview the highlighted option; in play mode pressed keys use the
// color chosen under LIGHTS (menu_key_color).

typedef enum {
	BTN_MENU = 0,			// GP18
	BTN_REFRESH,			// GP19
	BTN_AUDIO,				// GP20
	BTN_COUNT
} Button;

typedef enum {
	PRESS_SHORT,
	PRESS_LONG
} PressKind;

typedef struct {
	uint8_t		sound;			// index into the SOUND menu
	uint8_t		volume;			// 0..10, in tenths
	uint8_t		brightness;		// 1..8
	bool		idle_glow;		// dim colour on every key while playing
	ColorId		key_color;		// COL_OFF = follow the sound's own colour
	bool		muted;
} Settings;

// bits for MenuHooks.on_change, saying what moved
enum {
	CHG_SOUND	= 1 << 0,
	CHG_VOLUME	= 1 << 1,
	CHG_LIGHTS	= 1 << 2,
	CHG_MUTE	= 1 << 3
};

typedef struct {
	void	(*on_change)(uint8_t what);		// settings were changed
	void	(*on_reset_i2c)(void);			// REFRESH pressed in play mode
} MenuHooks;

void			menu_init(const MenuHooks* hooks);

const Settings*	menu_settings(void);

// the General MIDI program and LED colour of a sound
uint8_t			menu_sound_program(uint8_t sound);
ColorId			menu_sound_color(uint8_t sound);
const char*		menu_sound_name(uint8_t sound);

// which panels answered on the bus (bit n = panel n+1), for the status
// and PANELS screens
void			menu_set_panels(uint8_t mask);

bool			menu_active(void);

// In play mode:   MENU opens the menu, REFRESH resets the I2C buses,
//                 AUDIO toggles mute.
// In the menu:    MENU = next option, AUDIO = previous option,
//                 REFRESH = select / enter, long REFRESH = back,
//                 long MENU = close.
// Editing a value (after selecting it): MENU = up, AUDIO = down,
//                 REFRESH = done.
void			menu_button(Button b, PressKind kind);

// Panel 2's menu keys are consumed only while a matching mapping is
// active. Releases remain consumed even if the key changed screens.
bool			menu_key_event(uint8_t key, bool down);
bool			menu_key_is_mapped(uint8_t key);
ColorId			menu_key_led_color(uint8_t key);

// redraws into the OLED framebuffer if anything changed since last time
void			menu_render(void);

// forces the next menu_render() to draw, e.g. after the display was reinitialised
void			menu_redraw(void);

// colour of the highlighted option while the menu is open, COL_OFF if
// the menu is closed or the highlighted thing has no colour
ColorId			menu_led_preview(void);

// the colour a pressed key lights up in
ColorId			menu_key_color(void);

// LED brightness scale for the current setting, 0..255
uint8_t			menu_led_scale(void);

#ifdef __cplusplus
}
#endif
