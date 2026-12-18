#ifndef OMO_APP_H
#define OMO_APP_H

#include <stdint.h>
#include "omo_button.h"
#include "omo_charge_policy.h"

typedef enum {
    OMO_POWER_BOOT = 0,
    OMO_POWER_RUN_USB,
    OMO_POWER_RUN_BATTERY,
    OMO_POWER_SHUTDOWN
} omo_power_state_t;

typedef struct {
    uint8_t usb_present;
    /* Set after board-level initialization and power hold are established. */
    uint8_t boot_complete;
    uint8_t button_pressed;
    uint8_t button_short_press;
    uint8_t button_long_press;
    /* Set only when ntc contains a fresh sample for all three channels. */
    uint8_t ntc_sample_ready;
    /* Elapsed time since the previous omo_app_step call. */
    uint16_t elapsed_ms;
    omo_ntc_frame_t ntc;
} omo_app_input_t;

typedef struct {
    omo_power_state_t power_state;
    uint8_t fan_level;
    uint8_t charger_enabled;
    uint8_t keep_power_requested;
} omo_app_output_t;

typedef struct {
    omo_power_state_t power_state;
    uint8_t fan_level;
    uint8_t charge_entered;
    uint8_t charge_auto_on;
    uint8_t prev_usb_present;
    uint16_t idle_ms;
    uint16_t ntc_sample_age_ms;
    omo_charge_policy_t charge_policy;
} omo_app_t;

void omo_app_init(omo_app_t *app);
void omo_app_step(omo_app_t *app, const omo_app_input_t *input,
                  omo_app_output_t *output);

#endif
