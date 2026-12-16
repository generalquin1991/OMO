#include "SYSCFG.h"
#include "omo_board.h"
#include "menu.h"

static void delay_us(uint16_t time)
{
    uint16_t index;

    for (index = 0; index < time; index++) {
        NOP();
    }
}

/* Current PWM compare for the fan soft-start ramp. */
static uint16_t g_fan_compare;

/* Owned by the TIM4 ISR; main code reads it through the tick/time API. */
static volatile uint16_t g_omo_tick;
/* Cleared by any ADC read that changes channel/reference away from ISENSE. */
static uint8_t g_omo_isense_ref_ready;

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
    /* TIM2 clock source: T2CKSRC[2:0]=011 -> HIRC x2 = 32 MHz (per FT61F145
     * datasheet 11.2.1.1 and the official FT61F14x_TIM2_PWM example). */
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
    /* Prescaler: fCK_CNT = 32 MHz / 2^PSC. PSC=5 -> 1 MHz, ARR=999 -> 1 kHz. */
    TIM2PSCR = OMO_FAN_TIM2_PSC;
    TIM2ARRH = (OMO_FAN_PWM_PERIOD_TICKS - 1u) >> 8;
    TIM2ARRL = (OMO_FAN_PWM_PERIOD_TICKS - 1u) & 0x00FFu;
    TIM2CCR1H = 0;
    TIM2CCR1L = 0;
    g_fan_compare = 0;
    TIM2EGR = 0B00000001;
    /* Auto-reload preload enabled; start the up-counting timer. */
    TIM2CR1 = 0B10000101;
}

void omo_board_fan_set_level(uint8_t level)
{
    uint16_t target;
    uint16_t step;

    if (level == 0u) {
        target = (uint16_t)(OMO_FAN_PWM_PERIOD_TICKS / 100u) * OMO_FAN_OFF_PERCENT;
    } else if (level == 1u) {
        target = (uint16_t)(OMO_FAN_PWM_PERIOD_TICKS / 100u) * OMO_FAN_LOW_PERCENT;
    } else {
        target = (uint16_t)(OMO_FAN_PWM_PERIOD_TICKS / 100u) * OMO_FAN_HIGH_PERCENT;
    }

    /* Called once per 10 ms main loop. Ramp up gently to limit inrush
     * current through the 5V boost; ramp down immediately on stop/downshift. */
    step = (uint16_t)(OMO_FAN_PWM_PERIOD_TICKS / 100u) * OMO_FAN_SOFT_START_STEP_PERCENT;
    if (g_fan_compare < target) {
        g_fan_compare += step;
        if (g_fan_compare > target) {
            g_fan_compare = target;
        }
    } else {
        g_fan_compare = target;
    }
    TIM2CCR1H = g_fan_compare >> 8;
    TIM2CCR1L = g_fan_compare & 0x00FFu;
}

#if OMO_ADC_VREF_MV != 2000u || OMO_ADC_VDD_DIVISOR != 4u
#error "omo_board_vdd_read_mv scaling assumes a 2.0V reference and VDD/4"
#endif
#if OMO_ADC_ISENSE_VREF_MV != 500u || OMO_ISENSE_MA_PER_MILLIVOLT != 100u
#error "omo_board_isense_x8_to_ma scaling assumes a 0.5V reference and 100 mA/mV"
#endif

static uint16_t adc_convert_once(void)
{
    ADCON0 |= 0B00000010;
    while (ADCON0 & 0B00000010) {
        ;
    }
    return (uint16_t)(((uint16_t)ADRESH << 8) | ADRESL);
}

/*
 * ADCON1: right aligned, FOSC/64, GND negative ref; bit0 selects VDD (1) or
 * internal (0) positive ref. ADCON2 bits 7:6 pick the internal ref level.
 */
static uint16_t adc_convert(uint8_t adcon1, uint8_t adcon2, uint8_t channel,
                            uint16_t settle_us)
{
    g_omo_isense_ref_ready = 0u;
    PCKEN |= 0B00000001;
    ADCON1 = adcon1;
    ADCON2 = adcon2;
    ADCON0 = (channel << 4) | 0B00000001;
    ADON = 1;
    delay_us(settle_us);
    return adc_convert_once();
}

uint16_t omo_board_vdd_read_mv(void)
{
    uint16_t adc_raw;

    /* Internal 2V reference; ADC channel 7 is VDD/4. */
    adc_raw = adc_convert(0B11100100, 0B01000000, OMO_ADC_VDD_CHANNEL,
                          OMO_ADC_VREF_SETTLE_US);
    /* VDD = code / 4096 * 2V * 4 = code * 125/64 = 2*code - 3*code/64, rounded. */
    return (uint16_t)((adc_raw << 1) - (((adc_raw << 1) + adc_raw + 31u) >> 6));
}

uint16_t omo_board_isense_sample_raw(void)
{
    /* R23 10 mOhm low-side fan shunt -> R22 1k / C12 100nF -> PC0/AN5. */
    if (!g_omo_isense_ref_ready) {
        /* Internal 0.5V reference; the first conversion after switching is discarded. */
        (void)adc_convert(0B11100100, 0B00000000, OMO_ADC_ISENSE_CHANNEL,
                          OMO_ADC_ISENSE_VREF_SETTLE_US);
        g_omo_isense_ref_ready = 1u;
    }
    return adc_convert_once();
}

uint16_t omo_board_isense_x8_to_ma(uint16_t code_x8)
{
    /*
     * mA = code / 4096 * 500 mV * 100 mA/mV = code_x8 * 1.52588.
     * 1 + 1/2 + 1/32 - 1/256 = 1.52734 (+0.1%); max 32760 -> 50036 fits.
     */
    return (uint16_t)(code_x8 + (code_x8 >> 1) + (code_x8 >> 5) - (code_x8 >> 8));
}

uint16_t omo_board_adc_read_channel(uint8_t channel)
{
    return adc_convert(0B11100101, 0B00000000, channel, OMO_ADC_SETTLE_US); /* VDD/GND refs. */
}

void omo_board_ntc_bias_enable(void)
{
    /* Q1 is P-channel: pull NTC_EN low to connect VSYS_SW to NTC_COM_ANA. */
    PORTB &= 0B11011111;
}

void omo_board_ntc_read_raw(uint16_t raw[3])
{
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

void omo_board_tick_init(void)
{
    /* FMD TIM4 example: system clock 16 MHz / 2^4, ARR 124 -> 125 us update. */
    PCKEN |= 0B00001000;
    TIM4CR1 = 0B00000101; /* System clock, update on overflow only, enabled. */
    TIM4IER = 0B00000001;
    TIM4SR = 0B00000000;
    TIM4EGR = 0B00000000;
    TIM4CNTR = 0;
    TIM4PSCR = 0B00000100;
    TIM4ARR = 124;
    g_omo_tick = 0u;
    INTCON |= 0B11000000; /* GIE and PEIE. */
}

void omo_board_tick_isr(void)
{
    if (T4UIE && T4UIF) {
        T4UIF = 1; /* Write 1 to clear. */
        g_omo_tick++;
    }
}

uint16_t omo_board_tick_read(void)
{
    uint16_t tick;

    T4UIE = 0;
    tick = g_omo_tick;
    T4UIE = 1;
    return tick;
}

void omo_board_time_read(omo_board_time_t *time)
{
    T4UIE = 0;
    time->tick = g_omo_tick;
    time->sub_us = TIM4CNTR;
    /* An overflow pending while T4UIE is off has not reached g_omo_tick yet. */
    if (T4UIF) {
        time->tick++;
        time->sub_us = TIM4CNTR;
    }
    T4UIE = 1;
}

uint16_t omo_board_time_elapsed_us(const omo_board_time_t *from,
                                   const omo_board_time_t *to)
{
    uint16_t ticks;

    ticks = (uint16_t)(to->tick - from->tick);
    if (ticks > OMO_TIME_ELAPSED_MAX_TICKS) {
        return 0xFFFFu;
    }
    /* ticks * 125 = ticks * 128 - ticks * 2 - ticks. */
    return (uint16_t)((ticks << 7) - (ticks << 1) - ticks + to->sub_us - from->sub_us);
}
