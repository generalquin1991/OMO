#include "omo_charge_policy.h"

#define OMO_CHARGE_CUTOFF_MIN_DECI_C 0
#define OMO_CHARGE_CUTOFF_MAX_DECI_C 600
#define OMO_CHARGE_RECOVERY_MIN_DECI_C 70
#define OMO_CHARGE_RECOVERY_MAX_DECI_C 580
#define OMO_CHARGE_RECOVERY_TIME_MS 5000u

static uint16_t add_recovery_time(uint16_t current, uint16_t elapsed_ms,
                                  uint16_t limit)
{
    if (current >= limit || elapsed_ms >= (uint16_t)(limit - current)) {
        return limit;
    }
    return (uint16_t)(current + elapsed_ms);
}

void omo_charge_policy_init(omo_charge_policy_t *policy)
{
    policy->charge_enabled = 0;
    policy->recovery_tracking = 0;
    policy->sensor_fault = 0;
    policy->temperature_block = 0;
    policy->recovery_ms = 0;
}

void omo_charge_policy_update(omo_charge_policy_t *policy,
                              const omo_ntc_frame_t *frame,
                              uint16_t elapsed_ms)
{
    uint8_t index;
    uint8_t recovery_ok = 1;
    uint8_t invalid_sensor = 0;
    uint8_t outside_cutoff = 0;

    for (index = 0; index < OMO_NTC_COUNT; index++) {
        if (!frame->valid[index]) {
            invalid_sensor = 1;
            recovery_ok = 0;
        } else {
            int16_t temperature = frame->temperature_deci_c[index];
            if (temperature < OMO_CHARGE_CUTOFF_MIN_DECI_C ||
                temperature > OMO_CHARGE_CUTOFF_MAX_DECI_C) {
                outside_cutoff = 1;
                recovery_ok = 0;
            }
            if (temperature < OMO_CHARGE_RECOVERY_MIN_DECI_C ||
                temperature > OMO_CHARGE_RECOVERY_MAX_DECI_C) {
                recovery_ok = 0;
            }
        }
    }

    policy->sensor_fault = invalid_sensor;
    policy->temperature_block = outside_cutoff;

    if (invalid_sensor || outside_cutoff) {
        policy->charge_enabled = 0;
        policy->recovery_tracking = 0;
        policy->recovery_ms = 0;
        return;
    }

    if (policy->charge_enabled) {
        return;
    }

    if (!recovery_ok) {
        policy->recovery_tracking = 0;
        policy->recovery_ms = 0;
        return;
    }

    if (policy->recovery_tracking) {
        policy->recovery_ms = add_recovery_time(
            policy->recovery_ms, elapsed_ms, OMO_CHARGE_RECOVERY_TIME_MS);
    } else {
        policy->recovery_tracking = 1;
        policy->recovery_ms = 0;
    }
    if (policy->recovery_ms >= OMO_CHARGE_RECOVERY_TIME_MS) {
        policy->charge_enabled = 1;
    }
}

void omo_charge_policy_invalidate(omo_charge_policy_t *policy)
{
    policy->charge_enabled = 0;
    policy->recovery_tracking = 0;
    policy->sensor_fault = 1;
    policy->temperature_block = 0;
    policy->recovery_ms = 0;
}
