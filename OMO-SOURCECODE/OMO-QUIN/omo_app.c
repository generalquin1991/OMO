#include "omo_app.h"

#define OMO_IDLE_SHUTDOWN_MS 10000u

static omo_power_state_t g_power_state;
static uint8_t g_fan_level;
static uint16_t g_idle_ms;

static uint16_t add_limited_time(uint16_t current, uint16_t elapsed_ms,
                                 uint16_t limit)
{
    if (elapsed_ms >= (uint16_t)(limit - current)) {
        return limit;
    }
    return (uint16_t)(current + elapsed_ms);
}

void omo_app_init(void)
{
    g_power_state = OMO_POWER_BOOT;
    g_fan_level = 0u;
    g_idle_ms = 0u;
}

void omo_app_step(uint8_t usb_present, uint8_t button_pressed,
                  uint8_t button_short_press, uint8_t button_long_press,
                  uint16_t elapsed_ms)
{
    uint8_t user_activity = 0u;

    if (g_power_state == OMO_POWER_BOOT) {
        if (usb_present) {
            g_power_state = OMO_POWER_RUN_USB;
        } else if (button_long_press) {
            g_power_state = OMO_POWER_RUN_BATTERY;
            g_fan_level = 0u;
            g_idle_ms = 0u;
        } else if (!button_pressed) {
            g_power_state = OMO_POWER_SHUTDOWN;
        }
        return;
    }

    if (g_power_state == OMO_POWER_SHUTDOWN) {
        if (usb_present) {
            g_power_state = OMO_POWER_RUN_USB;
            g_idle_ms = 0u;
        } else if (button_long_press) {
            g_power_state = OMO_POWER_RUN_BATTERY;
            g_fan_level = 0u;
            g_idle_ms = 0u;
        }
        return;
    }

    g_power_state = usb_present ? OMO_POWER_RUN_USB : OMO_POWER_RUN_BATTERY;

    if (button_short_press) {
        g_fan_level++;
        if (g_fan_level > 2u) {
            g_fan_level = 0u;
        }
        user_activity = 1u;
    }

    if (button_long_press) {
        user_activity = 1u;
        if (usb_present) {
            g_fan_level = 0u;
        } else {
            g_power_state = OMO_POWER_SHUTDOWN;
            g_fan_level = 0u;
            g_idle_ms = 0u;
            return;
        }
    }

    if (usb_present || g_fan_level != 0u || button_pressed || user_activity) {
        g_idle_ms = 0u;
    } else {
        g_idle_ms = add_limited_time(g_idle_ms, elapsed_ms, OMO_IDLE_SHUTDOWN_MS);
        if (g_idle_ms >= OMO_IDLE_SHUTDOWN_MS) {
            g_power_state = OMO_POWER_SHUTDOWN;
            g_fan_level = 0u;
        }
    }
}

omo_power_state_t omo_app_power_state(void) { return g_power_state; }
uint8_t omo_app_fan_level(void) { return g_fan_level; }
uint8_t omo_app_keep_power(void) { return g_power_state != OMO_POWER_SHUTDOWN; }
