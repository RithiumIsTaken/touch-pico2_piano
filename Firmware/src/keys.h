#pragma once

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

// The touch keyboard: up to four panels, two MPR121 capacitive sensors
// each, on two I2C buses.  Panels that are not plugged in are simply
// absent from keys_panel_mask(); the rest keep working.

typedef void (*key_event_fn)(uint8_t note, bool down);

// brings both I2C buses up (and the shared IRQ pin).  Must run before
// the OLED is initialised, because the OLED lives on I2C0 too
void		keys_bus_init(void);

// probes and configures every MPR121.  Safe to call again
void		keys_init(void);

// bit n set = panel n+1 answered
uint8_t		keys_panel_mask(void);

// The REFRESH button: frees a bus that a slave is holding low, brings
// the buses back up and reconfigures every chip.  Any key that was down
// is reported released through cb first, so no note is left hanging
void		keys_reset(key_event_fn cb);

// Poll the sensors.  Cheap when idle: it only touches the bus when the
// shared IRQ line is asserted, or every few tens of ms as a fallback.
// cb gets one call per key edge, with the MIDI note number
void		keys_scan(key_event_fn cb);

// keys currently down on a panel (0-based): bit k = key k, C first
uint32_t	keys_down(uint8_t panel);

#ifdef __cplusplus
}
#endif
