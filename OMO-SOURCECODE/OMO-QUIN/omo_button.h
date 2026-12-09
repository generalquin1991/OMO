#ifndef OMO_BUTTON_H
#define OMO_BUTTON_H

#include <stdint.h>

typedef struct {
    uint16_t debounce_ms;
    uint16_t held_ms;
    uint8_t stable_pressed;
    uint8_t candidate_pressed;
    uint8_t long_sent;
    uint8_t short_press;
    uint8_t long_press;
    uint8_t press_event; /* One update only, on debounced press. */
} omo_button_t;

/* A button already held at MCU startup is ignored until it is released. */
void omo_button_init(omo_button_t *button, uint8_t initially_pressed);
/* elapsed_ms is time since the previous periodic update. */
void omo_button_update(omo_button_t *button, uint8_t raw_pressed, uint16_t elapsed_ms);

#endif
