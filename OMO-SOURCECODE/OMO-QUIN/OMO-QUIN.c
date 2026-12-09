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
;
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
static volatile uint16_t g_omo_ntc_raw[OMO_NTC_COUNT];
static uint16_t g_omo_ntc_frame_raw[OMO_NTC_COUNT];
static uint16_t g_omo_ntc_sample_elapsed_ms;
static uint16_t g_omo_uart_log_elapsed_ms;

static void uart_write_status(void);

static void application_init(void)
{
    uint8_t initial_usb_present;

    omo_board_init();
    omo_board_fan_pwm_init();
    omo_uart_init();
    omo_uart_write_text("OMO,BOOT\r\n");
    omo_app_init(&g_omo_app);

    /* Ignore any button already held during power-up until it is released. */
    omo_button_init(&g_omo_button, omo_board_button_pressed());
    initial_usb_present = omo_board_usb_present();

    g_omo_input.usb_present = initial_usb_present;
    g_omo_input.boot_complete = 1u;
    g_omo_input.elapsed_ms = OMO_MAIN_LOOP_PERIOD_MS;
    g_omo_input.ntc_sample_ready = 0u;
    omo_app_step(&g_omo_app, &g_omo_input, &g_omo_output);

    omo_board_ntc_read_raw(g_omo_ntc_frame_raw);
    g_omo_ntc_raw[0] = g_omo_ntc_frame_raw[0];
    g_omo_ntc_raw[1] = g_omo_ntc_frame_raw[1];
    g_omo_ntc_raw[2] = g_omo_ntc_frame_raw[2];
    g_omo_vdd_mv = omo_board_vdd_read_mv();
    g_omo_ntc_sample_elapsed_ms = 0u;
    g_omo_uart_log_elapsed_ms = 0u;
    uart_write_status();
}

static void uart_write_status(void)
{
    omo_uart_write_text("OMO,USB=");
    omo_uart_write_byte(omo_board_usb_present() ? '1' : '0');
    omo_uart_write_text(",STATE=");
    omo_uart_write_u16((uint16_t)g_omo_output.power_state);
    omo_uart_write_text(",BTN=");
    omo_uart_write_byte(g_omo_button.stable_pressed ? '1' : '0');
    omo_uart_write_text(",VDD=");
    omo_uart_write_u16(g_omo_vdd_mv);
    omo_uart_write_text(",FAN=");
    omo_uart_write_u16(g_omo_output.fan_level);
    omo_uart_write_text(",CHRG=");
    omo_uart_write_byte(omo_board_charger_charging() ? '1' : '0');
    omo_uart_write_text(",DONE=");
    omo_uart_write_byte(omo_board_charger_done() ? '1' : '0');
    omo_uart_write_text(",NTC1=");
    omo_uart_write_hex4(g_omo_ntc_raw[0]);
    omo_uart_write_text(",NTC2=");
    omo_uart_write_hex4(g_omo_ntc_raw[1]);
    omo_uart_write_text(",NTC3=");
    omo_uart_write_hex4(g_omo_ntc_raw[2]);
    omo_uart_write_crlf();
}

static void application_step(void)
{
    uint8_t usb_present;

    usb_present = omo_board_usb_present();
    omo_button_update(&g_omo_button, omo_board_button_pressed(),
                      OMO_MAIN_LOOP_PERIOD_MS);
    g_omo_input.usb_present = usb_present;
    g_omo_input.button_pressed = g_omo_button.stable_pressed;
    g_omo_input.button_short_press = g_omo_button.short_press;
    g_omo_input.button_long_press = g_omo_button.long_press;
    g_omo_input.ntc_sample_ready = 0u;
    g_omo_input.elapsed_ms = OMO_MAIN_LOOP_PERIOD_MS;

    /* Raw NTC diagnostics only; temperature conversion and charge policy TBD. */
    g_omo_ntc_sample_elapsed_ms += OMO_MAIN_LOOP_PERIOD_MS;
    if (g_omo_ntc_sample_elapsed_ms >= OMO_NTC_DIAGNOSTIC_PERIOD_MS) {
        omo_board_ntc_read_raw(g_omo_ntc_frame_raw);
        g_omo_ntc_raw[0] = g_omo_ntc_frame_raw[0];
        g_omo_ntc_raw[1] = g_omo_ntc_frame_raw[1];
        g_omo_ntc_raw[2] = g_omo_ntc_frame_raw[2];
        g_omo_vdd_mv = omo_board_vdd_read_mv();
        g_omo_ntc_sample_elapsed_ms = 0u;
    }

    omo_app_step(&g_omo_app, &g_omo_input, &g_omo_output);
    omo_board_fan_set_level(g_omo_output.fan_level);
    omo_board_led_set(omo_board_charger_charging(),
                      omo_board_charger_done());
    /* Apply power hold last; battery shutdown is the only path that releases it. */
    omo_board_keep_power(g_omo_output.keep_power_requested);

    g_omo_uart_log_elapsed_ms += OMO_MAIN_LOOP_PERIOD_MS;
    if (g_omo_uart_log_elapsed_ms >= OMO_UART_LOG_PERIOD_MS) {
        g_omo_uart_log_elapsed_ms = 0u;
        uart_write_status();
    }
    omo_board_sample_delay();
}

void main(void)
{
    application_init();
    for (;;) {
        application_step();
    }
}
//===========================================================
