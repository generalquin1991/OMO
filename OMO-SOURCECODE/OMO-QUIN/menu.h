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
#define OMO_ISENSE_AVG_SHIFT 4u /* 3..4: 16 x 4095 keeps the sum in 16 bits. */
#define OMO_ISENSE_AVG_SAMPLES (1u << OMO_ISENSE_AVG_SHIFT) /* 16 x 10 ms = 160 ms, 32 B RAM. */

/* NTC channels are sampled for diagnostics; temperature policy is TBD. */
#define OMO_NTC_DIAGNOSTIC_PERIOD_MS 1000u
/* Raw at or above this on all three NTCs = no battery pack (open pin, full scale). */
#define OMO_NTC_OPEN_RAW 4090u

/* Open-loop fan command: stop, low, high. Values are compare percentages. */
/* TIM2 clock = HIRC x2 = 32 MHz (TCKSRC=0x30). Prescaler divides it down:
 * TIM2PSCR=5 -> fCK_CNT = 32 MHz / 2^5 = 1 MHz. With ARR = 1000-1 the PWM
 * carrier is exactly 1 kHz, and 1 percent = 10 ticks. */
#define OMO_FAN_TIM2_PSC 5u /* TIM2 prescaler: 32 MHz / 32 = 1 MHz. */
#define OMO_FAN_PWM_PERIOD_TICKS 1000u
#define OMO_FAN_OFF_PERCENT 0u
#define OMO_FAN_LOW_PERCENT 80u
#define OMO_FAN_HIGH_PERCENT 100u
/* Soft start: duty ramp per 10 ms main loop. 2% => 0->100% in ~500 ms. */
#define OMO_FAN_SOFT_START_STEP_PERCENT 2u

/* Battery-low indication. In battery mode VDD tracks VBAT through Q2. */
/* VDD is sampled once per OMO_NTC_DIAGNOSTIC_PERIOD_MS (currently 1 s). */
#define OMO_BATT_LOW_MV 3300u /* Below this: low battery. */
#define OMO_BATT_RECOVER_MV 3450u /* Above this: clear (150 mV hysteresis). */
#define OMO_BATT_LOW_VOTES 3u /* Consecutive VDD samples (~3 s) to confirm. */

#endif
