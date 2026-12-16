//Project: OMO-QUIN.prj
// Device: FT61F145-TRB
// Memory: Flash 4KX14b, EEPROM 128X8b, SRAM 512X8b
// Author:
//Company:
//Version:
//   Date:
//===========================================================
//===========================================================
#include	"SYSCFG.h"
#include "omo_board.h"
#include "omo_app.h"
#include "omo_button.h"
#include "menu.h"
#include "omo_uart.h"
#include "omo_log.h"
//===========================================================
//Variable definition
volatile char W_TMP  @ 0x70 ;//系统占用不可以删除和修改
volatile char BSR_TMP  @ 0x71 ;
volatile uint16_t g_omo_vdd_mv;
void user_isr();//用户中断程序，不可删除
//===========================================================

//===========================================================
//Function name：interrupt ISR
//parameters：无
//returned value：无
//===========================================================
void interrupt ISR(void)
{
#asm;//系统设置不可以删除和修改
	NOP;//系统设置不可以删除和修改
	NOP;//系统设置不可以删除和修改
	NOP;//系统设置不可以删除和修改
	NOP;//系统设置不可以删除和修改
	NOP;//系统设置不可以删除和修改
	NOP;//系统设置不可以删除和修改
	NOP;//系统设置不可以删除和修改
	NOP;//系统设置不可以删除和修改
	NOP;//系统设置不可以删除和修改
	NOP;//系统设置不可以删除和修改
	NOP;//系统设置不可以删除和修改
	NOP;//系统设置不可以删除和修改
	NOP;//系统设置不可以删除和修改
	NOP;//系统设置不可以删除和修改
	NOP;//系统设置不可以删除和修改
	NOP;//系统设置不可以删除和修改
	NOP;//系统设置不可以删除和修改
	NOP;//系统设置不可以删除和修改
	NOP;//系统设置不可以删除和修改
	NOP;//系统设置不可以删除和修改
	NOP;//系统设置不可以删除和修改
#endasm;//系统设置不可以删除和修改
	user_isr(); //用户中断函数
}
void user_isr() //用户中断函数
{
    omo_board_tick_isr();
}


void pin_cfg(void)
{
;}
//===========================================================
//Function name：main
//parameters：无
//returned value：无
//===========================================================
static omo_app_t g_omo_app;
static omo_button_t g_omo_button;
static omo_app_input_t g_omo_input;
static omo_app_output_t g_omo_output;
static uint16_t g_omo_ntc_raw[OMO_NTC_COUNT];
static uint16_t g_omo_fan_current_ma;
static uint16_t g_omo_fan_current_adc_x10;
static uint16_t g_omo_fan_current_max_ma;
/* ISENSE moving average: last OMO_ISENSE_AVG_SAMPLES loop samples. */
static uint16_t g_omo_isense_window[OMO_ISENSE_AVG_SAMPLES];
#if OMO_ISENSE_AVG_SHIFT < 3u || OMO_ISENSE_AVG_SHIFT > 4u
#error "ISENSE average needs 3 fraction bits and a 16-bit sum"
#endif
static uint16_t g_omo_isense_sum;
static uint8_t g_omo_isense_index;
/* Highest single sample since the previous status line. */
static uint16_t g_omo_isense_max_raw;

/* Fills the whole window so the average is always sum >> OMO_ISENSE_AVG_SHIFT. */
static void isense_prefill(uint16_t raw)
{
    uint8_t index;

    for (index = 0u; index < OMO_ISENSE_AVG_SAMPLES; index++) {
        g_omo_isense_window[index] = raw;
    }
    g_omo_isense_sum = raw << OMO_ISENSE_AVG_SHIFT;
    g_omo_isense_index = 0u;
    g_omo_isense_max_raw = raw;
}

static void isense_push(uint16_t raw)
{
    g_omo_isense_sum -= g_omo_isense_window[g_omo_isense_index];
    g_omo_isense_window[g_omo_isense_index] = raw;
    g_omo_isense_sum += raw;
    g_omo_isense_index++;
    if (g_omo_isense_index >= OMO_ISENSE_AVG_SAMPLES) {
        g_omo_isense_index = 0u;
    }
    if (raw > g_omo_isense_max_raw) {
        g_omo_isense_max_raw = raw;
    }
}

static void isense_update_display(void)
{
    uint16_t mean_x8;

    mean_x8 = g_omo_isense_sum >> (OMO_ISENSE_AVG_SHIFT - 3u);
    g_omo_fan_current_ma = omo_board_isense_x8_to_ma(mean_x8);
    /* Mean code in 0.1 steps: x8 * 10 / 8 = x8 + x8 / 4. */
    g_omo_fan_current_adc_x10 = mean_x8 + (mean_x8 >> 2);
    g_omo_fan_current_max_ma = omo_board_isense_x8_to_ma(g_omo_isense_max_raw << 3);
    g_omo_isense_max_raw = 0u;
}
static uint16_t g_omo_loop_start_tick;
static omo_board_time_t g_omo_step_start;
static uint16_t g_omo_ntc_sample_elapsed_ms;
static uint8_t g_omo_ntc_bias_on;
static uint16_t g_omo_stat_elapsed_ms;
#if OMO_UART_LOG_PERIOD_MS != 1000u
#error "cpu= and loop= read busy ms and loop count directly from a 1000 ms window"
#endif
static uint16_t g_omo_stat_loops;
static uint16_t g_omo_stat_busy_ms;
static uint16_t g_omo_stat_busy_rem_us; /* 0..999, carried into busy_ms. */
static uint8_t g_omo_prev_button_pressed;
static uint8_t g_omo_prev_usb_present;
static uint8_t g_omo_prev_charging;
static uint8_t g_omo_prev_charge_done;
static omo_power_state_t g_omo_prev_power_state;
static uint8_t g_omo_prev_fan_level;
/* Battery-low indication: votes are counted on each 1 s VDD sample. */
static uint8_t g_omo_batt_low;
static uint8_t g_omo_batt_low_votes;
static uint8_t g_omo_batt_ok_votes;
static uint8_t g_omo_prev_batt_low;

static const char *power_state_name(omo_power_state_t state)
{
    if (state == OMO_POWER_BOOT) {
        return "BOOT";
    }
    if (state == OMO_POWER_RUN_USB) {
        return "RUN_USB";
    }
    if (state == OMO_POWER_RUN_BATTERY) {
        return "RUN_BATTERY";
    }
    return "SHUTDOWN";
}

static uint8_t fan_percent(uint8_t level)
{
    if (level == 0u) {
        return OMO_FAN_OFF_PERCENT;
    }
    if (level == 1u) {
        return OMO_FAN_LOW_PERCENT;
    }
    return OMO_FAN_HIGH_PERCENT;
}

static void log_field(const char *name, uint16_t value)
{
    omo_uart_write_text(name);
    omo_uart_write_u16(value);
}

static const char *usb_name(uint8_t present)
{
    return present ? "present" : "absent";
}

static const char *button_name(uint8_t pressed)
{
    return pressed ? "pressed" : "released";
}

/*
 * CHRG# low = charging (yes), STDBY# low = full (done). Both asserted is
 * reported as fault; the charger datasheet meaning of that combination is TBD.
 */
static const char *charger_name(uint8_t charging, uint8_t full)
{
    if (charging && full) {
        return "fault";
    }
    if (charging) {
        return "yes";
    }
    if (full) {
        return "done";
    }
    return "no";
}

static void log_change(const char *tag, const char *from, const char *to)
{
    omo_log_begin('I', tag);
    omo_uart_write_text(from);
    omo_uart_write_text(" -> ");
    omo_uart_write_text(to);
    omo_uart_write_crlf();
}

/*
 * H1/H2/H3 carry VBAT+/NTCx/VBAT-; with no pack the 10k pull-up from VSYS_SW
 * saturates the ADC. Any channel below full scale counts as a pack present.
 */
static uint8_t battery_present(void)
{
    uint8_t index;

    for (index = 0u; index < OMO_NTC_COUNT; index++) {
        if (g_omo_ntc_raw[index] < OMO_NTC_OPEN_RAW) {
            return 1u;
        }
    }
    return 0u;
}

/* U = USB present, B = battery only, N = neither (likely programmer power). */
static uint8_t power_source_letter(void)
{
    if (g_omo_prev_usb_present) {
        return 'U';
    }
    return battery_present() ? 'B' : 'N';
}

/* Debounced battery-low flag. Only battery-powered operation is judged. */
static void battery_low_update(uint16_t vdd_mv, uint8_t usb_present,
                               uint8_t pack_present)
{
    if (usb_present || !pack_present) {
        g_omo_batt_low = 0u;
        g_omo_batt_low_votes = 0u;
        g_omo_batt_ok_votes = 0u;
        return;
    }

    if (vdd_mv < OMO_BATT_LOW_MV) {
        if (g_omo_batt_low_votes < OMO_BATT_LOW_VOTES) {
            g_omo_batt_low_votes++;
        }
        g_omo_batt_ok_votes = 0u;
        if (g_omo_batt_low_votes >= OMO_BATT_LOW_VOTES) {
            g_omo_batt_low = 1u;
        }
    } else if (vdd_mv >= OMO_BATT_RECOVER_MV) {
        if (g_omo_batt_ok_votes < OMO_BATT_LOW_VOTES) {
            g_omo_batt_ok_votes++;
        }
        g_omo_batt_low_votes = 0u;
        if (g_omo_batt_ok_votes >= OMO_BATT_LOW_VOTES) {
            g_omo_batt_low = 0u;
        }
    } else {
        /* Inside the hysteresis band: hold the previous state. */
        g_omo_batt_low_votes = 0u;
        g_omo_batt_ok_votes = 0u;
    }
}

static void log_status(uint8_t with_perf, uint16_t loops_per_s,
                       uint16_t cpu_permille)
{
    omo_log_begin('I', "STAT");
    omo_uart_write_text("state=");
    omo_uart_write_byte(power_source_letter());
    omo_uart_write_text(" usb=");
    omo_uart_write_text(usb_name(g_omo_prev_usb_present));
    omo_uart_write_text(" button=");
    omo_uart_write_text(button_name(g_omo_button.stable_pressed));
    log_field(" fan=", fan_percent(g_omo_output.fan_level));
    omo_uart_write_byte('%');
    log_field(" fan_current=", g_omo_fan_current_ma);
    omo_uart_write_text("mA(adc=");
    omo_uart_write_u16_x10(g_omo_fan_current_adc_x10);
    log_field(") imax=", g_omo_fan_current_max_ma);
    omo_uart_write_text("mA");
    omo_uart_write_text(" chg=");
    omo_uart_write_text(charger_name(g_omo_prev_charging,
                                     g_omo_prev_charge_done));
    log_field(" vdd=", g_omo_vdd_mv);
    omo_uart_write_text("mV");
    log_field(" ntc1=", g_omo_ntc_raw[0]);
    log_field(" ntc2=", g_omo_ntc_raw[1]);
    log_field(" ntc3=", g_omo_ntc_raw[2]);
    if (with_perf) {
        log_field(" loop=", loops_per_s);
        omo_uart_write_text("/s cpu=");
        omo_uart_write_u16_x10(cpu_permille);
        omo_uart_write_byte('%');
    }
    omo_uart_write_crlf();
}


static void application_init(void)
{
    uint8_t initial_usb_present;

    omo_board_init();
    omo_board_fan_pwm_init();
    omo_uart_init();
    /* After board/UART init: both clear INTCON, the tick sets GIE/PEIE. */
    omo_board_tick_init();
    OMO_LOGI("APP", "boot");
    omo_app_init(&g_omo_app);

    /* Ignore any button already held during power-up until it is released. */
    omo_button_init(&g_omo_button, omo_board_button_pressed());
    g_omo_prev_button_pressed = g_omo_button.stable_pressed;
    initial_usb_present = omo_board_usb_present();
    g_omo_prev_usb_present = initial_usb_present;
    g_omo_prev_charging = omo_board_charger_charging();
    g_omo_prev_charge_done = omo_board_charger_done();

    g_omo_input.usb_present = initial_usb_present;
    g_omo_input.boot_complete = 1u;
    g_omo_input.elapsed_ms = OMO_MAIN_LOOP_PERIOD_MS;
    g_omo_input.ntc_sample_ready = 0u;
    omo_app_step(&g_omo_app, &g_omo_input, &g_omo_output);

    omo_board_ntc_bias_enable();
    g_omo_loop_start_tick = omo_board_tick_read();
    while ((uint16_t)(omo_board_tick_read() - g_omo_loop_start_tick) <
           (uint16_t)(OMO_MAIN_LOOP_PERIOD_MS * OMO_TICKS_PER_MS)) {
        ;
    }
    omo_board_ntc_read_raw(g_omo_ntc_raw);
    g_omo_vdd_mv = omo_board_vdd_read_mv();
    battery_low_update(g_omo_vdd_mv, initial_usb_present, battery_present());
    g_omo_prev_batt_low = g_omo_batt_low;
    isense_prefill(omo_board_isense_sample_raw());
    isense_update_display();
    g_omo_ntc_sample_elapsed_ms = 0u;
    g_omo_stat_elapsed_ms = 0u;
    g_omo_stat_loops = 0u;
    g_omo_stat_busy_ms = 0u;
    g_omo_stat_busy_rem_us = 0u;
    log_status(0u, 0u, 0u);
    g_omo_loop_start_tick = omo_board_tick_read();
    omo_board_time_read(&g_omo_step_start);
}

/* Idles until the next loop period and returns the real elapsed time. */
static uint16_t wait_next_period(void)
{
    omo_board_time_t step_end;
    uint16_t elapsed_ticks;
    uint16_t elapsed_ms;
    uint16_t busy_us;

    omo_board_time_read(&step_end);
    busy_us = omo_board_time_elapsed_us(&g_omo_step_start, &step_end);
    while (busy_us >= 1000u) {
        busy_us -= 1000u;
        g_omo_stat_busy_ms++;
    }
    g_omo_stat_busy_rem_us += busy_us;
    if (g_omo_stat_busy_rem_us >= 1000u) {
        g_omo_stat_busy_rem_us -= 1000u;
        g_omo_stat_busy_ms++;
    }
    do {
        elapsed_ticks = (uint16_t)(omo_board_tick_read() - g_omo_loop_start_tick);
    } while (elapsed_ticks < (uint16_t)(OMO_MAIN_LOOP_PERIOD_MS * OMO_TICKS_PER_MS));
    omo_board_time_read(&g_omo_step_start);

    elapsed_ms = elapsed_ticks / OMO_TICKS_PER_MS;
    g_omo_loop_start_tick += (uint16_t)(elapsed_ms * OMO_TICKS_PER_MS);
    return elapsed_ms;
}

static void application_step(uint16_t elapsed_ms)
{
    uint8_t usb_present;
    uint8_t charging;
    uint8_t charge_done;

    usb_present = omo_board_usb_present();
    omo_button_update(&g_omo_button, omo_board_button_pressed(), elapsed_ms);
    if (g_omo_button.press_event) {
        OMO_LOGI("BUTTON", "pressed");
    }
    if (g_omo_button.long_press) {
        OMO_LOGI("BUTTON", "long press");
    }
    if (g_omo_button.stable_pressed != g_omo_prev_button_pressed) {
        g_omo_prev_button_pressed = g_omo_button.stable_pressed;
        if (!g_omo_prev_button_pressed) {
            if (g_omo_button.short_press) {
                OMO_LOGI("BUTTON", "released (short press)");
            } else {
                OMO_LOGI("BUTTON", "released");
            }
        }
    }
    if (usb_present != g_omo_prev_usb_present) {
        log_change("USB", usb_name(g_omo_prev_usb_present),
                   usb_name(usb_present));
        g_omo_prev_usb_present = usb_present;
    }
    g_omo_input.usb_present = usb_present;
    g_omo_input.button_pressed = g_omo_button.stable_pressed;
    g_omo_input.button_short_press = g_omo_button.short_press;
    g_omo_input.button_long_press = g_omo_button.long_press;
    g_omo_input.ntc_sample_ready = 0u;
    g_omo_input.elapsed_ms = elapsed_ms;

    /* Raw NTC diagnostics only; temperature conversion and charge policy TBD. */
    /* Bias on one loop (>= 10 ms, 10 RC) before the read, then off again. */
    g_omo_ntc_sample_elapsed_ms += elapsed_ms;
    if (g_omo_ntc_bias_on) {
        omo_board_ntc_read_raw(g_omo_ntc_raw);
        g_omo_vdd_mv = omo_board_vdd_read_mv();
        battery_low_update(g_omo_vdd_mv, usb_present, battery_present());
        g_omo_ntc_bias_on = 0u;
        g_omo_ntc_sample_elapsed_ms = 0u;
    } else if (g_omo_ntc_sample_elapsed_ms >= OMO_NTC_DIAGNOSTIC_PERIOD_MS) {
        omo_board_ntc_bias_enable();
        g_omo_ntc_bias_on = 1u;
    }
    /* One conversion per loop spreads samples over fan ripple and PWM phase. */
    isense_push(omo_board_isense_sample_raw());

    omo_app_step(&g_omo_app, &g_omo_input, &g_omo_output);
    if (g_omo_output.power_state != g_omo_prev_power_state) {
        omo_log_begin('I', "APP");
        omo_uart_write_text("state ");
        omo_uart_write_text(power_state_name(g_omo_prev_power_state));
        omo_uart_write_text(" -> ");
        omo_uart_write_text(power_state_name(g_omo_output.power_state));
        omo_uart_write_crlf();
        g_omo_prev_power_state = g_omo_output.power_state;
    }
    if (g_omo_output.fan_level != g_omo_prev_fan_level) {
        omo_log_begin('I', "FAN");
        log_field("", fan_percent(g_omo_prev_fan_level));
        log_field("% -> ", fan_percent(g_omo_output.fan_level));
        omo_uart_write_byte('%');
        omo_uart_write_crlf();
        g_omo_prev_fan_level = g_omo_output.fan_level;
    }

    charging = omo_board_charger_charging();
    charge_done = omo_board_charger_done();
    if (charging != g_omo_prev_charging ||
        charge_done != g_omo_prev_charge_done) {
        log_change("CHARGER",
                   charger_name(g_omo_prev_charging, g_omo_prev_charge_done),
                   charger_name(charging, charge_done));
        g_omo_prev_charging = charging;
        g_omo_prev_charge_done = charge_done;
    }

    omo_board_fan_set_level(g_omo_output.fan_level);

    if (g_omo_batt_low != g_omo_prev_batt_low) {
        log_change("BATT", g_omo_prev_batt_low ? "low" : "normal",
                   g_omo_batt_low ? "low" : "normal");
        g_omo_prev_batt_low = g_omo_batt_low;
    }
    if (g_omo_output.power_state == OMO_POWER_SHUTDOWN) {
        /* Powered off: both indicators off. */
        omo_board_led_set(0u, 0u);
    } else {
        /* Green stays on while powered; red adds on low battery. */
        omo_board_led_set(g_omo_batt_low, 1u);
    }
    /* Apply power hold last; battery shutdown is the only path that releases it. */
    omo_board_keep_power(g_omo_output.keep_power_requested);

    g_omo_stat_loops++;
    g_omo_stat_elapsed_ms += elapsed_ms;
    if (g_omo_stat_elapsed_ms >= OMO_UART_LOG_PERIOD_MS) {
        uint16_t cpu_permille;
        uint16_t loops_per_s;

        /*
         * Fixed 1000 ms windows: the overshoot is carried into the next window,
         * so busy ms is the busy share in 0.1% units and loops is per second.
         */
        g_omo_stat_elapsed_ms -= OMO_UART_LOG_PERIOD_MS;
        cpu_permille = g_omo_stat_busy_ms;
        if (cpu_permille > 1000u) {
            cpu_permille = 1000u;
        }
        loops_per_s = g_omo_stat_loops;
        isense_update_display();
        g_omo_stat_loops = 0u;
        g_omo_stat_busy_ms = 0u;
        log_status(1u, loops_per_s, cpu_permille);
    }
}

void main(void)
{
    application_init();
    for (;;) {
        application_step(wait_next_period());
    }
}
//===========================================================
