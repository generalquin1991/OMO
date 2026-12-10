#ifndef OMO_APP_H
#define OMO_APP_H

#include <stdint.h>

typedef enum {
    OMO_POWER_BOOT = 0,
    OMO_POWER_RUN_USB,
    OMO_POWER_RUN_BATTERY,
    OMO_POWER_SHUTDOWN
} omo_power_state_t;

void omo_app_init(void);
void omo_app_step(uint8_t usb_present, uint8_t button_pressed,
                  uint8_t button_short_press, uint8_t button_long_press,
                  uint16_t elapsed_ms);
omo_power_state_t omo_app_power_state(void);
uint8_t omo_app_fan_level(void);
uint8_t omo_app_keep_power(void);

#endif
