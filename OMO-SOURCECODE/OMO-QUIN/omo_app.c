#include "omo_app.h"

#define OMO_IDLE_SHUTDOWN_MS 20000u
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
    app->fan_level = 1u; /* Boot straight into low speed so the fan runs on power-up. */
    app->idle_ms = 0;
    app->charge_entered = 0;
    app->charge_auto_on = 0;
    app->prev_usb_present = 0;
    app->ntc_sample_age_ms = 0;
    omo_charge_policy_init(&app->charge_policy);
}

void omo_app_step(omo_app_t *app, const omo_app_input_t *input,
                  omo_app_output_t *output)
{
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
        /* Powered off to save battery. A short press wakes it back up. */
        if (input->button_short_press) {
            app->power_state = OMO_POWER_RUN_BATTERY;
            app->fan_level = 1u;
            app->idle_ms = 0;
        }
        publish_output(app, output);
        return;
    }

    /* Track USB power source; the fan keeps its level when USB is removed. */
    app->power_state = input->usb_present ?
        OMO_POWER_RUN_USB : OMO_POWER_RUN_BATTERY;

    /* Reset the charge-session flag on USB removal so the next plug-in
     * auto-starts the fan again as a fresh charging indicator. */
    if (app->prev_usb_present && !input->usb_present) {
        app->charge_entered = 0;
        app->charge_auto_on = 0;
    }
    app->prev_usb_present = input->usb_present;

    if (input->usb_present) {
        /* EE2: plugging in USB auto-starts the fan at low speed as a
         * charging indicator. This happens once per charge session. */
        if (!app->charge_entered) {
            app->charge_entered = 1u;
            app->fan_level = 1u;
            app->charge_auto_on = 1u;
        }

        if (input->button_short_press) {
            /* First press stops the auto-started charging fan; subsequent
             * presses follow the normal stop->low->high->stop cycle. */
            if (app->charge_auto_on) {
                app->charge_auto_on = 0u;
                app->fan_level = 0u;      /* stop the auto-started fan. */
            } else if (app->fan_level >= 2u) {
                app->fan_level = 0u;      /* high -> stop. */
            } else {
                app->fan_level++;         /* stop->low, low->high. */
            }
        }
        /* Never auto-shutdown while USB is plugged in. */
        app->idle_ms = 0;
    } else {
        /* EE3 battery mode: short press cycles stop->low->high->stop. */
        if (input->button_short_press) {
            if (app->fan_level >= 2u) {
                app->fan_level = 0u; /* high -> stop (power off). */
            } else {
                app->fan_level++;    /* stop->low, low->high. */
            }
            app->idle_ms = 0;
        }

        /* Long press (5 s) in any state turns the power off immediately. */
        if (input->button_long_press) {
            app->power_state = OMO_POWER_SHUTDOWN;
            app->fan_level = 0u;
            app->idle_ms = 0;
            publish_output(app, output);
            return;
        }

        /* Idle timer: fan stopped for OMO_IDLE_SHUTDOWN_MS -> real power off. */
        if (app->fan_level == 0u) {
            app->idle_ms = add_limited_time(app->idle_ms, input->elapsed_ms,
                                            OMO_IDLE_SHUTDOWN_MS);
            if (app->idle_ms >= OMO_IDLE_SHUTDOWN_MS) {
                app->power_state = OMO_POWER_SHUTDOWN;
                app->fan_level = 0u;
                publish_output(app, output);
                return;
            }
        } else {
            app->idle_ms = 0;
        }
    }

    publish_output(app, output);
}
