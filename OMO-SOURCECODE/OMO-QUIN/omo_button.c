#include "omo_button.h"

#define OMO_BUTTON_DEBOUNCE_MS 100u
#define OMO_BUTTON_LONG_PRESS_MS 3000u

static uint16_t g_debounce_ms;
static uint16_t g_held_ms;
static uint8_t g_stable_pressed;
static uint8_t g_candidate_pressed;
static uint8_t g_long_sent;
static uint8_t g_short_press;
static uint8_t g_long_press;
static uint8_t g_press_event;

static uint16_t add_limited(uint16_t value, uint16_t increment, uint16_t limit)
{
    if (increment >= (uint16_t)(limit - value)) {
        return limit;
    }
    return (uint16_t)(value + increment);
}

void omo_button_init(uint8_t initially_pressed)
{
    g_debounce_ms = 0u;
    g_held_ms = 0u;
    g_stable_pressed = initially_pressed ? 1u : 0u;
    g_candidate_pressed = g_stable_pressed;
    /* A button held as the MCU powers up must still be timed for long-press boot. */
    g_long_sent = 0u;
    g_short_press = 0u;
    g_long_press = 0u;
    g_press_event = 0u;
}

void omo_button_update(uint8_t raw_pressed, uint16_t elapsed_ms)
{
    uint8_t pressed = raw_pressed ? 1u : 0u;
    uint8_t just_pressed = 0u;

    g_short_press = 0u;
    g_long_press = 0u;
    g_press_event = 0u;

    if (pressed != g_candidate_pressed) {
        g_candidate_pressed = pressed;
        g_debounce_ms = 0u;
    } else if (g_candidate_pressed != g_stable_pressed) {
        g_debounce_ms = add_limited(g_debounce_ms, elapsed_ms,
                                    OMO_BUTTON_DEBOUNCE_MS);
        if (g_debounce_ms >= OMO_BUTTON_DEBOUNCE_MS) {
            g_stable_pressed = g_candidate_pressed;
            g_debounce_ms = 0u;
            if (g_stable_pressed) {
                g_held_ms = 0u;
                g_long_sent = 0u;
                just_pressed = 1u;
                g_press_event = 1u;
            } else {
                if (!g_long_sent) {
                    g_short_press = 1u;
                }
                g_held_ms = 0u;
                g_long_sent = 0u;
            }
        }
    }

    if (g_stable_pressed && !just_pressed &&
        g_candidate_pressed == g_stable_pressed && !g_long_sent) {
        g_held_ms = add_limited(g_held_ms, elapsed_ms,
                                OMO_BUTTON_LONG_PRESS_MS);
        if (g_held_ms >= OMO_BUTTON_LONG_PRESS_MS) {
            g_long_press = 1u;
            g_long_sent = 1u;
        }
    }
}

uint8_t omo_button_stable_pressed(void) { return g_stable_pressed; }
uint8_t omo_button_press_event(void) { return g_press_event; }
uint8_t omo_button_short_press(void) { return g_short_press; }
uint8_t omo_button_long_press(void) { return g_long_press; }
