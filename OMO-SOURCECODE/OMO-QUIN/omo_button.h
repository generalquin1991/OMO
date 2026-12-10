#ifndef OMO_BUTTON_H
#define OMO_BUTTON_H

#include <stdint.h>

/* An initially held button is timed, allowing a long press to boot on battery. */
void omo_button_init(uint8_t initially_pressed);
/* elapsed_ms is time since the previous periodic update. */
void omo_button_update(uint8_t raw_pressed, uint16_t elapsed_ms);
uint8_t omo_button_stable_pressed(void);
uint8_t omo_button_press_event(void);
uint8_t omo_button_short_press(void);
uint8_t omo_button_long_press(void);

#endif
