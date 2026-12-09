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
void omo_board_sample_delay(void);

#endif
