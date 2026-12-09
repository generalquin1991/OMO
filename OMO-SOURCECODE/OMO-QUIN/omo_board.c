#include "SYSCFG.h"
#include "omo_board.h"

#define OMO_PWM_PERIOD_TICKS 1000u
#define OMO_PWM_TEST_COMPARE 500u
#define OMO_ISENSE_ADC_MAX 4095u
#define OMO_ISENSE_MA_PER_MILLIVOLT 100u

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

    /* Hold the system power latch on through Q3 before enabling PB7 output. */
    PORTB |= 0B10000000;
    TRISB &= 0B01111111;

    /* PA5 is the fan PWM output (MCU_PWM_F). */
    TRISA &= 0B11011111;

    /* Configure board sense/control pins as inputs until their behavior is approved. */
    TRISA |= 0B10011100;
    TRISB |= 0B00111111;

    /* PC0 is the ISENSE ADC input; MCLRE must be configured as GPIO. */
    TRISC |= 0B00000001;
    /* ANSELA selects ADC analog channels independent of GPIO port. */
    ANSELA |= 0B00100111; /* AN0, AN1, AN2, AN5: NTC1/3/2 and ISENSE */

    omo_board_led_set(0u, 0u);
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

void omo_board_led_self_test(void)
{
    omo_board_led_set(1u, 0u);
    delay_ms(250u);
    omo_board_led_set(0u, 1u);
    delay_ms(250u);
    omo_board_led_set(1u, 1u);
    delay_ms(250u);
    omo_board_led_set(0u, 0u);
}

void omo_board_fan_pwm_init(void)
{
    uint16_t compare;

    /* The official FMD TIM2 example uses a 1000-tick period and 50% compare. */
    compare = OMO_PWM_TEST_COMPARE;
    PCKEN |= 0B00000100;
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
    TIM2ARRH = (OMO_PWM_PERIOD_TICKS - 1u) >> 8;
    TIM2ARRL = (OMO_PWM_PERIOD_TICKS - 1u) & 0x00FFu;
    TIM2CCR1H = compare >> 8;
    TIM2CCR1L = compare & 0x00FFu;
    TIM2EGR = 0B00000001;
    /* Auto-reload preload enabled; start the up-counting timer. */
    TIM2CR1 = 0B10000101;
}

uint16_t omo_board_isense_read_raw(void)
{
    PCKEN |= 0B00000001;
    /* Right-aligned 12-bit sample, FOSC/64, VDD/GND references. */
    ADCON1 = 0B11100101;
    ADCON2 = 0;
    /* Select AN5 (PC0), use software trigger, then enable the ADC. */
    ADCON0 = 0B01010001;
    ADON = 1;
    delay_us(100u);
    ADCON0 |= 0B00000010;
    while (ADCON0 & 0B00000010) {
        ;
    }
    return (uint16_t)(((uint16_t)ADRESH << 8) | ADRESL);
}

uint16_t omo_board_isense_to_ma(uint16_t adc_raw, uint16_t vdd_mv)
{
    uint32_t numerator;
    uint32_t whole_mv;
    uint32_t remainder;

    /* 10 mOhm converts each sensed millivolt to 100 mA. */
    numerator = (uint32_t)adc_raw * (uint32_t)vdd_mv;
    whole_mv = numerator / OMO_ISENSE_ADC_MAX;
    remainder = numerator % OMO_ISENSE_ADC_MAX;
    numerator = whole_mv * OMO_ISENSE_MA_PER_MILLIVOLT;
    numerator += (remainder * OMO_ISENSE_MA_PER_MILLIVOLT) /
                 OMO_ISENSE_ADC_MAX;
    if (numerator > 65535u) {
        return 65535u;
    }
    return (uint16_t)numerator;
}

void omo_board_sample_delay(void)
{
    delay_ms(10u);
}
