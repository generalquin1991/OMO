#ifndef OMO_BUTTON_H
#define OMO_BUTTON_H

#include <stdint.h>

/* A button already held at MCU startup is ignored until it is released. */
void omo_button_init(uint8_t initially_pressed);
/* elapsed_ms is time since the previous periodic update. */
void omo_button_update(uint8_t raw_pressed, uint16_t elapsed_ms);
uint8_t omo_button_stable_pressed(void);
uint8_t omo_button_press_event(void);
uint8_t omo_button_short_press(void);
uint8_t omo_button_long_press(void);

#endif
