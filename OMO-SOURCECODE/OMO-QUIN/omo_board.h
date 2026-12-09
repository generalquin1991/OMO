#ifndef OMO_BOARD_H
#define OMO_BOARD_H

#include <stdint.h>

void omo_board_init(void);
void omo_board_led_set(uint8_t red_on, uint8_t green_on);
void omo_board_led_self_test(void);
void omo_board_fan_pwm_init(void);
uint16_t omo_board_isense_read_raw(void);
uint16_t omo_board_isense_to_ma(uint16_t adc_raw, uint16_t vdd_mv);
void omo_board_sample_delay(void);

#endif
