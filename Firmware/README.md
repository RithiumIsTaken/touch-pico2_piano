# Touch piano firmware

Capacitive-touch piano on a Waveshare RP2350-Plus (16 MB).  The synth is
[PicoSynth](https://github.com/raybellis/PicoSynth) by Ray Bellis (GPLv3, so
this firmware is GPLv3 too); see `README_PICOSYNTH.md` for the engine itself.

## What runs where

| core | job |
|---|---|
| 1 | PicoSynth audio loop: MIDI queue -> synth engine -> 48 kHz stereo I2S |
| 0 | MPR121 touch scan -> MIDI notes, buttons, OLED menu, panel 2 LEDs, USB MIDI (timer) |

Touch, USB MIDI and the menu all reach the synth through the same MIDI queue.

## Controls

Play mode:

| button | short press |
|---|---|
| MENU (GP18) | open the menu |
| REFRESH (GP19) | reset the I2C buses (clears a stuck bus, re-probes panels, re-inits the OLED) |
| AUDIO (GP20) | mute / unmute |

In the menu:

| button | action |
|---|---|
| MENU | next option |
| AUDIO | previous option |
| REFRESH | select / enter / start editing a value |
| REFRESH, hold | back (closes the menu from the top level) |
| MENU, hold | close the menu |

While editing a value (volume, brightness): MENU = up, AUDIO = down, REFRESH = done.

Panel 2's keys can also control the menu. The default layout maps C2–D#2
to the four main-menu options, G3/A3 to previous/next, A#3 to back, and
B3 to select. Key actions and LED colours are configured independently on
each screen in `src/menu_config.c`.

## Screen

Title bar on top with the name of the current menu; below it four option
rows, each starting with a boxed two-letter colour code (`RD OR YL GN CY BL
MG WH`). While the menu is open, mapped keys show their configured LED
colors and other panel 2 LEDs preview the highlighted option. In play mode
a pressed key lights in the key colour
(LIGHTS > Key color; `Auto` follows the current sound's colour).

`tools/host_render.c` + `tools/host_render.py` render the real menu code to a
PNG on a PC, for checking layout without hardware.

`menu_configurator/index.html` is an offline editor for menu pages, options,
submenu links, per-screen key actions, and key LED colours. Its 128×64 canvas
can place and move text, outlines, filled boxes, lines, dynamic page titles
and option lists, and built-in note/check/arrow/speaker icons. Enable the
canvas layout per page to replace the standard screen arrangement; the
dynamic option-list element continues to show selection and values.

Open the page in a browser, load `src/menu_config.c` (or a saved JSON
project), then export the updated C source and replace `src/menu_config.c`.
The C source embeds the project data in a comment so the editor can load it
again; the firmware uses the compiled tables below that comment. The OLED is
monochrome, so the configurator preview shows the row's two-letter color
code (`RD`, `OR`, `YL`, `GN`, `CY`, `BL`, `MG`, `WH`) rather than colored
pixels.

## Files added to PicoSynth

`oled.c/.h` display driver, `menu.c/.h` menu runtime, `menu_config.c/.h`
screen and key-action tables, `keys.c/.h` MPR121 scanning, `leds.c/.h` +
`ws2812.pio` key LEDs, `colors.c/.h` palette,
`config.h` pins and layout, `font5x7.h`, and a new `main.cxx`.  The stock
LCD, serial-MIDI and benchmark code is gone; audio and USB MIDI are as
upstream.

## Assumptions to check against the real boards (all in `src/config.h`)

* OLED is an SSD1306 at 0x3C on **I2C0** (shared with the left panels).  SH1106
  modules need `OLED_COLUMN_OFFSET 2`.  `OLED_FLIP` rotates it.
* MPR121 addresses: panel 1/3 = 0x5A, 0x5B; panel 2/4 = 0x5C, 0x5D.
* Electrode e of a chip is key e (C first) - edit `ELECTRODE_TO_KEY` if routed differently.
* LED n under key n of panel 2, C first - set `LED_REVERSED` otherwise.
* WS2812 LEDs run GRB at 800 kHz; the brightness setting caps at 64/255.
* AUDIO button is a software mute (channel volume 0); it does not drive the DAC XSMT pin.
* Touch thresholds (`MPR_TOUCH_THRESH`, `MPR_RELEASE_THRESH`) need tuning on real pads.

## Build

Needs the Pico SDK (with TinyUSB submodule) and pico-extras, CMake 3.30+ and
`arm-none-eabi-gcc`.

```
export PICO_SDK_PATH=/path/to/pico-sdk
export PICO_EXTRAS_PATH=/path/to/pico-extras
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j8          # build/TouchPiano.uf2
```
