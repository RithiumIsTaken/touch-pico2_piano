#pragma once

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

// The key LEDs of panel 2 (C2..B3), a chain of LED_COUNT WS2812B-4020s on
// PIN_LED0.  Panel 2's data comes in from the dock, so it is the first
// pixels of the left chain; panel 1 would follow on the same pin.

void		leds_init(void);

// LED i of the panel, colour as 0xRRGGBB (already scaled for brightness)
void		leds_set(unsigned i, uint32_t rgb);

// 0xRRGGBB scaled by scale/255
uint32_t	leds_scale(uint32_t rgb, uint8_t scale);

// pushes the frame to the strip, but only if it differs from the last
// one sent, so calling this every loop costs nothing while nothing moves
void		leds_show(void);

#ifdef __cplusplus
}
#endif
