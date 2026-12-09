#ifndef OMO_CHARGE_POLICY_H
#define OMO_CHARGE_POLICY_H

#include <stdint.h>

#define OMO_NTC_COUNT 3u
#define OMO_NTC_SAMPLE_PERIOD_MS 1000u

typedef struct {
    uint8_t valid[OMO_NTC_COUNT];
    /* Temperatures are signed tenths of a degree Celsius. */
    int16_t temperature_deci_c[OMO_NTC_COUNT];
} omo_ntc_frame_t;

typedef struct {
    uint8_t charge_enabled;
    uint8_t recovery_tracking;
    uint8_t sensor_fault;
    uint8_t temperature_block;
    uint16_t recovery_ms;
} omo_charge_policy_t;

void omo_charge_policy_init(omo_charge_policy_t *policy);
/* Call per fresh scan; elapsed_ms is time since the previous scan. */
void omo_charge_policy_update(omo_charge_policy_t *policy,
                              const omo_ntc_frame_t *frame,
                              uint16_t elapsed_ms);
void omo_charge_policy_invalidate(omo_charge_policy_t *policy);

#endif
