#include "omo_button.h"

#define OMO_BUTTON_DEBOUNCE_MS 100u
#define OMO_BUTTON_LONG_PRESS_MS 3000u

static uint16_t add_limited(uint16_t value, uint16_t increment, uint16_t limit)
{
    if (increment >= (uint16_t)(limit - value)) {
        return limit;
    }
    return (uint16_t)(value + increment);
}

void omo_button_init(omo_button_t *button, uint8_t initially_pressed)
{
    button->debounce_ms = 0;
    button->held_ms = 0;
    button->stable_pressed = initially_pressed ? 1u : 0u;
    button->candidate_pressed = button->stable_pressed;
    button->long_sent = initially_pressed ? 1u : 0u;
    button->short_press = 0;
    button->long_press = 0;
    button->press_event = 0;
}

void omo_button_update(omo_button_t *button, uint8_t raw_pressed, uint16_t elapsed_ms)
{
    uint8_t pressed = raw_pressed ? 1u : 0u;
    uint8_t just_pressed = 0;

    button->short_press = 0;
    button->long_press = 0;
    button->press_event = 0;

    if (pressed != button->candidate_pressed) {
        button->candidate_pressed = pressed;
        button->debounce_ms = 0;
    } else if (button->candidate_pressed != button->stable_pressed) {
        button->debounce_ms = add_limited(button->debounce_ms, elapsed_ms,
                                           OMO_BUTTON_DEBOUNCE_MS);
        if (button->debounce_ms >= OMO_BUTTON_DEBOUNCE_MS) {
            button->stable_pressed = button->candidate_pressed;
            button->debounce_ms = 0;
            if (button->stable_pressed) {
                button->held_ms = 0;
                button->long_sent = 0;
                just_pressed = 1;
                button->press_event = 1;
            } else {
                if (!button->long_sent) {
                    button->short_press = 1;
                }
                button->held_ms = 0;
                button->long_sent = 0;
            }
        }
    }

    if (button->stable_pressed && !just_pressed &&
        button->candidate_pressed == button->stable_pressed &&
        !button->long_sent) {
        button->held_ms = add_limited(button->held_ms, elapsed_ms,
                                       OMO_BUTTON_LONG_PRESS_MS);
        if (button->held_ms >= OMO_BUTTON_LONG_PRESS_MS) {
            button->long_press = 1;
            button->long_sent = 1;
        }
    }
}
