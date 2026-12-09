#ifndef OMO_MENU_H
#define OMO_MENU_H

/* Product application loop and diagnostics. */
#define OMO_LOG_LEVEL 3u /* ERROR/WARN/INFO; DEBUG/VERBOSE compiled out. */
#define OMO_UART_BAUD_DIVISOR 26u /* 16MHz/(16*26) = 38462 baud, 38400 +0.16%. */
#define OMO_UART_LOG_PERIOD_MS 1000u
#define OMO_MAIN_LOOP_PERIOD_MS 10u
#define OMO_TICK_US 125u /* TIM4 update period. */
#define OMO_TICKS_PER_MS 8u
#define OMO_ADC_SETTLE_US 100u
#define OMO_ADC_MAX_COUNT 4095u
#define OMO_ADC_VREF_MV 2000u
#define OMO_ADC_VDD_CHANNEL 7u
#define OMO_ADC_VDD_DIVISOR 4u
#define OMO_ADC_VREF_SETTLE_US 1000u /* 2.0V ref: datasheet typical 450 us, ~2x margin. */
#define OMO_ISENSE_MA_PER_MILLIVOLT 100u /* R23 10 mOhm low-side fan shunt. */
#define OMO_ADC_ISENSE_CHANNEL 5u /* PC0/AN5 */
#define OMO_ADC_ISENSE_VREF_MV 500u /* Internal 0.5V: ~12.2 mA per code. */
#define OMO_ADC_ISENSE_VREF_SETTLE_US 1000u /* 0.5V ref: datasheet typical 250 us, ~4x margin. */
/* ISENSE: one conversion per main loop; moving average of the last 2^SHIFT. */
#define OMO_ISENSE_AVG_SHIFT 5u /* 3..7: the average is taken by shifting, not dividing. */
#define OMO_ISENSE_AVG_SAMPLES (1u << OMO_ISENSE_AVG_SHIFT) /* 32 x 10 ms = 320 ms, 64 B RAM. */

/* NTC channels are sampled for diagnostics; temperature policy is TBD. */
#define OMO_NTC_DIAGNOSTIC_PERIOD_MS 1000u
/* Raw at or above this on all three NTCs = no battery pack (open pin, full scale). */
#define OMO_NTC_OPEN_RAW 4090u

/* Open-loop fan command: stop, low, high. Values are compare percentages. */
#define OMO_FAN_PWM_PERIOD_TICKS 1000u
#define OMO_FAN_OFF_PERCENT 0u
#define OMO_FAN_LOW_PERCENT 80u
#define OMO_FAN_HIGH_PERCENT 100u

#endif
