#pragma once

// Board-level configuration for the touch piano.  Everything that depends
// on how the PCBs are wired lives here, so a layout change is a one-file
// edit.  Pin numbers are GP numbers.

//--------------------------------------------------------------------+
// Pins (from the main-board schematic)
//--------------------------------------------------------------------+

// panel buses: I2C0 serves the left panels (1, 2), I2C1 the right (3, 4)
#define PIN_I2C0_SDA		4
#define PIN_I2C0_SCL		5
#define PIN_I2C1_SDA		6
#define PIN_I2C1_SCL		7

// shared, active-low interrupt from every MPR121
#define PIN_PANEL_IRQ		8

// WS2812 data out.  LED0 feeds the left chain (panel 2, then panel 1),
// LED1 the right chain (panel 3, then panel 4)
#define PIN_LED0			11
#define PIN_LED1			12

// buttons, wired to GND, internal pull-ups used
#define PIN_BTN_MENU		18
#define PIN_BTN_REFRESH		19
#define PIN_BTN_AUDIO		20

// I2S (informational: CMakeLists.txt passes these to pico_audio_i2s)
//   DIN = GP26, BCK = GP27, LRCK = GP28

//--------------------------------------------------------------------+
// OLED
//--------------------------------------------------------------------+

// ASSUMPTION: the OLED shares the left panel bus (I2C0, GP4/GP5).  Its
// address (0x3C) does not clash with the MPR121s (0x5A-0x5D).  If it
// ends up on its own pins, change OLED_I2C and the two pin numbers.
#define OLED_I2C			i2c1
#define OLED_SDA_PIN		PIN_I2C1_SDA
#define OLED_SCL_PIN		PIN_I2C1_SCL
#define OLED_ADDR			0x3C

// 0 for an SSD1306, 2 for most 1.3" SH1106 modules (132-column RAM)
#define OLED_COLUMN_OFFSET	0

// set to 1 if the picture is upside down
#define OLED_FLIP			0

// bus clock, shared with the panels
#define I2C_BAUD			400000

//--------------------------------------------------------------------+
// Keyboard layout
//--------------------------------------------------------------------+

#define NUM_PANELS			4
#define KEYS_PER_PANEL		24		// two octaves, C to B
#define KEYS_PER_CHIP		12		// one MPR121

// MIDI note of the lowest key.  C4 = 60, so C0 = 12 and the 96 keys span
// C0..B7 (12..107).  Panel 2 therefore covers C2..B3 (36..59)
#define LOWEST_NOTE			12

// panel index (0-based) whose LEDs are driven.  Only panel 2 for now
#define LED_PANEL			1
#define LED_COUNT			KEYS_PER_PANEL

// ASSUMPTION: LED n in the chain sits under key n of the panel, C first.
// Set to 1 if the strip runs the other way
#define LED_REVERSED		0

// which bus a panel is on: panels 1 and 2 are the left pair (I2C0),
// panels 3 and 4 the right pair (I2C1)
#define PANEL_BUS(p)		((p) < 2 ? i2c0 : i2c1)
#define PANEL_SDA(p)		((p) < 2 ? PIN_I2C0_SDA : PIN_I2C1_SDA)
#define PANEL_SCL(p)		((p) < 2 ? PIN_I2C0_SCL : PIN_I2C1_SCL)

// ASSUMPTION: the two MPR121s on a panel take consecutive addresses, and
// the second panel on each bus takes the next pair up:
//     panel 1 / 3: 0x5A, 0x5B        panel 2 / 4: 0x5C, 0x5D
// (chip 0 carries the panel's lower 12 keys, chip 1 the upper 12).  The
// MPR121 ADDR pin only reaches 0x5A..0x5D, so this is the natural split
// for two chips per panel.  Match it to the 0 ohm ADDR resistors on the
// real panels, or change the macro
#define MPR_ADDR(panel, chip)	(0x5A + (((panel) & 1) * 2) + (chip))

// ASSUMPTION: electrode e of a chip is key e of that chip's 12, in pitch
// order from C.  If the routing differs, list the key (0..11) each
// electrode serves
#define ELECTRODE_TO_KEY	{ 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11 }

// the default key velocity, since a capacitive pad has no velocity
#define DEFAULT_VELOCITY	100

// MPR121 touch / release thresholds in counts.  Big copper pads usually
// want these tuned on the real hardware
#define MPR_TOUCH_THRESH	12
#define MPR_RELEASE_THRESH	6
