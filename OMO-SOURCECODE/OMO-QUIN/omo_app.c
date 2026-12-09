#include "omo_app.h"

#define OMO_IDLE_SHUTDOWN_MS 10000u
#define OMO_NTC_SAMPLE_TIMEOUT_MS 2500u

static uint16_t add_limited_time(uint16_t current, uint16_t elapsed_ms,
                                 uint16_t limit)
{
    if (elapsed_ms >= (uint16_t)(limit - current)) {
        return limit;
    }
    return (uint16_t)(current + elapsed_ms);
}

static void publish_output(const omo_app_t *app, omo_app_output_t *output)
{
    output->power_state = app->power_state;
    output->fan_level = app->fan_level;
    output->charger_enabled = app->charge_policy.charge_enabled;
    output->keep_power_requested =
        (app->power_state == OMO_POWER_SHUTDOWN) ? 0u : 1u;
}

void omo_app_init(omo_app_t *app)
{
    app->power_state = OMO_POWER_BOOT;
    app->fan_level = 0;
    app->idle_ms = 0;
    app->ntc_sample_age_ms = 0;
    omo_charge_policy_init(&app->charge_policy);
}

void omo_app_step(omo_app_t *app, const omo_app_input_t *input,
                  omo_app_output_t *output)
{
    uint8_t user_activity = 0;

    if (input->ntc_sample_ready) {
        uint16_t sample_interval_ms = add_limited_time(
            app->ntc_sample_age_ms, input->elapsed_ms,
            OMO_NTC_SAMPLE_TIMEOUT_MS);
        omo_charge_policy_update(&app->charge_policy, &input->ntc,
                                 sample_interval_ms);
        app->ntc_sample_age_ms = 0;
    } else {
        app->ntc_sample_age_ms = add_limited_time(
            app->ntc_sample_age_ms, input->elapsed_ms,
            OMO_NTC_SAMPLE_TIMEOUT_MS);
        if (app->ntc_sample_age_ms >= OMO_NTC_SAMPLE_TIMEOUT_MS) {
            omo_charge_policy_invalidate(&app->charge_policy);
        }
    }

    if (app->power_state == OMO_POWER_BOOT) {
        if (input->boot_complete) {
            app->power_state = input->usb_present ?
                OMO_POWER_RUN_USB : OMO_POWER_RUN_BATTERY;
        }
        publish_output(app, output);
        return;
    }

    if (app->power_state == OMO_POWER_SHUTDOWN) {
        if (input->usb_present) {
            app->power_state = OMO_POWER_RUN_USB;
            app->idle_ms = 0;
        } else if (input->button_long_press) {
            app->power_state = OMO_POWER_RUN_BATTERY;
            app->fan_level = 0;
            app->idle_ms = 0;
        }
        publish_output(app, output);
        return;
    }

    app->power_state = input->usb_present ?
        OMO_POWER_RUN_USB : OMO_POWER_RUN_BATTERY;

    if (input->button_short_press) {
        app->fan_level++;
        if (app->fan_level > 2u) {
            app->fan_level = 0;
        }
        user_activity = 1;
    }

    if (input->button_long_press) {
        user_activity = 1;
        if (input->usb_present) {
            app->fan_level = 0;
        } else {
            app->power_state = OMO_POWER_SHUTDOWN;
            app->fan_level = 0;
            app->idle_ms = 0;
            publish_output(app, output);
            return;
        }
    }

    if (input->usb_present || app->fan_level != 0u ||
        input->button_pressed || user_activity) {
        app->idle_ms = 0;
    } else {
        app->idle_ms = add_limited_time(app->idle_ms, input->elapsed_ms,
                                        OMO_IDLE_SHUTDOWN_MS);
        if (app->idle_ms >= OMO_IDLE_SHUTDOWN_MS) {
            app->power_state = OMO_POWER_SHUTDOWN;
            app->fan_level = 0;
        }
    }

    publish_output(app, output);
}
