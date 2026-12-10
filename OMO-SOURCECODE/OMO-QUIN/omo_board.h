#ifndef OMO_BOARD_H
#define OMO_BOARD_H

#include <stdint.h>

/* Number of independently sampled battery thermistor inputs on this board. */
#define OMO_NTC_COUNT 3u

void omo_board_init(void);
uint8_t omo_board_button_pressed(void);
uint8_t omo_board_usb_present(void);
uint8_t omo_board_charger_charging(void);
uint8_t omo_board_charger_done(void);
void omo_board_led_set(uint8_t red_on, uint8_t green_on);
void omo_board_fan_pwm_init(void);
void omo_board_fan_set_level(uint8_t level);
/*
 * Each NTC input is 10k pull-up + 100nF (tau 1 ms): enable the bias at least
 * 10 ms before reading. omo_board_ntc_read_raw() turns the bias off again.
 */
void omo_board_ntc_bias_enable(void);
void omo_board_ntc_read_raw(uint16_t raw[OMO_NTC_COUNT]);
void omo_board_keep_power(uint8_t keep_on);
uint16_t omo_board_adc_read_channel(uint8_t channel);
uint16_t omo_board_vdd_read_mv(void);
/*
 * One ISENSE conversion (12-bit code, 0.5V reference). The reference is
 * re-settled only after another ADC read has changed it.
 */
uint16_t omo_board_isense_sample_raw(void);
/* code_x8: mean 12-bit code times 8 (0..32760), so averages keep 3 fraction bits. */
uint16_t omo_board_isense_x8_to_ma(uint16_t code_x8);
/* TIM4 time base: one tick is OMO_TICK_US; tick count wraps at 16 bits. */
void omo_board_tick_init(void);
void omo_board_tick_isr(void); /* Call only from the interrupt handler. */
uint16_t omo_board_tick_read(void);
/* Microsecond timestamp: TIM4 counts 1 us per step from 0 to 124 within a tick. */
typedef struct {
    uint16_t tick;
    uint8_t sub_us;
} omo_board_time_t;

void omo_board_time_read(omo_board_time_t *time);
/* 16-bit result: intervals over 511 ticks (about 63.9 ms) return 0xFFFF. */
#define OMO_TIME_ELAPSED_MAX_TICKS 511u
uint16_t omo_board_time_elapsed_us(const omo_board_time_t *from,
                                   const omo_board_time_t *to);

#endif
