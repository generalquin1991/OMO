#include "SYSCFG.h"
#include "omo_board.h"
#include "menu.h"

static void delay_us(unsigned char time)
{
    unsigned char index;

    for (index = 0; index < time; index++) {
        NOP();
    }
}

static void delay_ms(unsigned char time)
{
    unsigned char index;

    for (index = 0; index < time; index++) {
        delay_us(197u);
        delay_us(197u);
        delay_us(197u);
        delay_us(197u);
        delay_us(197u);
    }
}

static void set_charger_enabled(uint8_t enabled);

void omo_board_init(void)
{
    /* Internal high-speed clock at 16 MHz, matching the FMD GPIO example. */
    OSCCON = 0B01110001;
    INTCON = 0;

    /* PA0/PA1 drive the two LED transistors; PA5 drives the fan PWM gate. */
    PORTA = 0;
    /* PA0, PA1 and PA5 are outputs; the other PA pins stay inputs. */
    TRISA = 0B11011100;
    ANSELA = 0;

    /*
     * Configure PB latches before output directions:
     * PB3 CE high enables charging; PB5 NTC bias is off; PB7 POWER_HOLD high
     * turns Q3 on and pulls the PMOS gate low. PB0 needs a pull-up for STDBY#.
     */
    PORTB = 0B10101000;
    WPUB = 0B00000001;
    TRISB = 0B01010111; /* PB7/PB5/PB3 outputs; status/sense pins inputs. */

    /* PA5 is the fan PWM output (MCU_PWM_F). */
    TRISA &= 0B11011111;

    /* PB2 USB sense, PB4 CHRG#, and PB0 STDBY# are inputs. */
    TRISB |= 0B00010111;
    /* PA3/AN1 NTC3, PA4/AN2 NTC2, PA7/AN4 NTC common are inputs. */
    TRISA |= 0B10011000;
    /* PC0/AN5 ISENSE and PC1 BUTTON require GPIO config options. */
    TRISC |= 0B00000011;

    /* ANSELA selects ADC channel numbers across ports. */
    ANSELA |= 0B00110111; /* AN0/1/2/4/5: NTC1/3/2/common, ISENSE. */

    omo_board_led_set(0u, 0u);
    set_charger_enabled(1u);
}

void omo_board_led_set(uint8_t red_on, uint8_t green_on)
{
    if (red_on) {
        PORTA |= 0B00000001;
    } else {
        PORTA &= 0B11111110;
    }

    if (green_on) {
        PORTA |= 0B00000010;
    } else {
        PORTA &= 0B11111101;
    }
}

void omo_board_fan_pwm_init(void)
{
    PCKEN |= 0B00000100;
    TRISA &= 0B11011111;
    /* TIM2 clock source: HIRC/2. */
    TCKSRC = 0B00110000;
    CKOCON = 0B00100000;

    /* Configure TIM2 channel 1 in PWM mode on PA5, with no interrupts. */
    TIM2CR1 = 0B00000000;
    TIM2IER = 0B00000000;
    TIM2SR1 = 0B00000000;
    TIM2SR2 = 0B00000000;
    TIM2CCMR1 = 0B01101000;
    /* Enable CH1 with non-inverted output polarity. */
    TIM2CCER1 = 0B00000001;
    TIM2CCER2 = 0B00000000;
    TIM2CNTRH = 0;
    TIM2CNTRL = 0;
    TIM2ARRH = (OMO_FAN_PWM_PERIOD_TICKS - 1u) >> 8;
    TIM2ARRL = (OMO_FAN_PWM_PERIOD_TICKS - 1u) & 0x00FFu;
    TIM2CCR1H = 0;
    TIM2CCR1L = 0;
    TIM2EGR = 0B00000001;
    /* Auto-reload preload enabled; start the up-counting timer. */
    TIM2CR1 = 0B10000101;
}

void omo_board_fan_set_level(uint8_t level)
{
    uint16_t compare;

    if (level == 0u) {
        compare = OMO_FAN_PWM_PERIOD_TICKS * OMO_FAN_OFF_PERCENT / 100u;
    } else if (level == 1u) {
        compare = OMO_FAN_PWM_PERIOD_TICKS * OMO_FAN_LOW_PERCENT / 100u;
    } else {
        compare = OMO_FAN_PWM_PERIOD_TICKS * OMO_FAN_HIGH_PERCENT / 100u;
    }
    TIM2CCR1H = compare >> 8;
    TIM2CCR1L = compare & 0x00FFu;
}

uint16_t omo_board_vdd_read_mv(void)
{
    uint32_t scaled_code;
    uint16_t adc_raw;

    PCKEN |= 0B00000001;
    /* Right-aligned, FOSC/64, GND negative reference, internal positive ref. */
    ADCON1 = 0B11100100;
    /* Internal reference = 2V; ADC channel 7 is VDD/4. */
    ADCON2 = 0B01000000;
    ADCON0 = (OMO_ADC_VDD_CHANNEL << 4) | 0B00000001;
    ADON = 1;
    delay_us(OMO_ADC_VREF_SETTLE_US);
    ADCON0 |= 0B00000010;
    while (ADCON0 & 0B00000010) {
        ;
    }
    adc_raw = (uint16_t)(((uint16_t)ADRESH << 8) | ADRESL);

    /* VDD = (ADC code / 4096) * 2V * 4. */
    scaled_code = (uint32_t)adc_raw * OMO_ADC_VREF_MV * OMO_ADC_VDD_DIVISOR;
    return (uint16_t)((scaled_code + 2048u) / 4096u);
}

uint16_t omo_board_adc_read_channel(uint8_t channel)
{
    PCKEN |= 0B00000001;
    ADCON1 = 0B11100101; /* 12-bit right aligned, FOSC/64, VDD/GND refs. */
    ADCON2 = 0;
    ADCON0 = (channel << 4) | 0B00000001; /* software trigger, ADC on */
    ADON = 1;
    delay_us(OMO_ADC_SETTLE_US);
    ADCON0 |= 0B00000010;
    while (ADCON0 & 0B00000010) {
        ;
    }
    return (uint16_t)(((uint16_t)ADRESH << 8) | ADRESL);
}

void omo_board_ntc_read_raw(uint16_t raw[3])
{
    /* Q1 is P-channel: pull NTC_EN low to connect VSYS_SW to NTC_COM_ANA. */
    PORTB &= 0B11011111;
    raw[0] = omo_board_adc_read_channel(0u); /* NTC1 / PB1 / AN0 */
    raw[1] = omo_board_adc_read_channel(2u); /* NTC2 / PA4 / AN2 */
    raw[2] = omo_board_adc_read_channel(1u); /* NTC3 / PA3 / AN1 */
    PORTB |= 0B00100000;
}

uint8_t omo_board_button_pressed(void)
{
    return (PORTC & 0B00000010) ? 0u : 1u;
}

uint8_t omo_board_usb_present(void)
{
    return (PORTB & 0B00000100) ? 1u : 0u;
}

uint8_t omo_board_charger_charging(void)
{
    return (PORTB & 0B00010000) ? 0u : 1u;
}

uint8_t omo_board_charger_done(void)
{
    return (PORTB & 0B00000001) ? 0u : 1u;
}

static void set_charger_enabled(uint8_t enabled)
{
    /* PB3 shares CE; its external VUSB/GND divider defines reset-time bias. */
    if (enabled) {
        PORTB |= 0B00001000;
    } else {
        PORTB &= 0B11110111;
    }
}

void omo_board_keep_power(uint8_t keep_on)
{
    if (keep_on) {
        PORTB |= 0B10000000; /* Q3 on pulls the P-MOS gate low to hold power. */
    } else {
        /* CE remains enabled on USB; only relinquish hold on battery shutdown. */
        if (omo_board_usb_present()) {
            PORTB |= 0B10000000;
        } else {
            PORTB &= 0B01111111;
        }
    }
}

void omo_board_sample_delay(void)
{
    delay_ms(OMO_MAIN_LOOP_PERIOD_MS);
}
