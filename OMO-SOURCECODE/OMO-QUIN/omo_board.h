#ifndef OMO_BOARD_H
#define OMO_BOARD_H

#include <stdint.h>

void omo_board_init(void);
uint8_t omo_board_button_pressed(void);
uint8_t omo_board_usb_present(void);
uint8_t omo_board_charger_charging(void);
uint8_t omo_board_charger_done(void);
void omo_board_led_set(uint8_t red_on, uint8_t green_on);
void omo_board_fan_pwm_init(void);
void omo_board_fan_set_level(uint8_t level);
void omo_board_ntc_read_raw(uint16_t raw[3]);
void omo_board_keep_power(uint8_t keep_on);
uint16_t omo_board_adc_read_channel(uint8_t channel);
uint16_t omo_board_vdd_read_mv(void);
/*
 * One ISENSE conversion (12-bit code, 0.5V reference). The reference is
 * re-settled only after another ADC read has changed it.
 */
uint16_t omo_board_isense_sample_raw(void);
uint16_t omo_board_isense_raw_to_ma(uint32_t raw_sum, uint16_t count);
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
/* Valid for intervals shorter than the 16-bit tick wrap (about 8.1 s). */
uint32_t omo_board_time_elapsed_us(const omo_board_time_t *from,
                                   const omo_board_time_t *to);

#endif
