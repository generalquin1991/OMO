#ifndef OMO_MENU_H
#define OMO_MENU_H

/* Product application loop and diagnostics. */
#define OMO_UART_BAUD_DIVISOR 104u /* FOSC=16MHz, baud approximately 9615. */
#define OMO_UART_LOG_PERIOD_MS 1000u
#define OMO_MAIN_LOOP_PERIOD_MS 10u
#define OMO_ADC_SETTLE_US 100u
#define OMO_ADC_MAX_COUNT 4095u
#define OMO_ADC_VREF_MV 2000u
#define OMO_ADC_VDD_CHANNEL 7u
#define OMO_ADC_VDD_DIVISOR 4u
#define OMO_ADC_VREF_SETTLE_US 450u
#define OMO_ISENSE_MA_PER_MILLIVOLT 100u /* 10 mOhm shunt */

/* NTC channels are sampled for diagnostics; temperature policy is TBD. */
#define OMO_NTC_DIAGNOSTIC_PERIOD_MS 1000u

/* Open-loop fan command: stop, low, high. Values are compare percentages. */
#define OMO_FAN_PWM_PERIOD_TICKS 1000u
#define OMO_FAN_OFF_PERCENT 0u
#define OMO_FAN_LOW_PERCENT 80u
#define OMO_FAN_HIGH_PERCENT 100u

#endif
