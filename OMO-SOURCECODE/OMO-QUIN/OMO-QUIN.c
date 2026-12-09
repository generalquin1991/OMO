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
//===========================================================
//Variable definition
volatile char W_TMP  @ 0x70 ;//系统占用不可以删除和修改
volatile char BSR_TMP  @ 0x71 ;
volatile uint16_t g_omo_isense_adc_raw;
volatile uint16_t g_omo_isense_current_ma;
volatile uint16_t g_omo_isense_vdd_mv;//系统占用不可以删除和修改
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
static void hardware_bringup_init(void)
{
    omo_board_init();
    omo_board_led_self_test();
    omo_board_led_set(0u, 1u);
    omo_board_fan_pwm_init();
}

static void hardware_bringup_step(void)
{
    g_omo_isense_adc_raw = omo_board_isense_read_raw();
    if (g_omo_isense_vdd_mv != 0u) {
        g_omo_isense_current_ma = omo_board_isense_to_ma(
            g_omo_isense_adc_raw, g_omo_isense_vdd_mv);
    } else {
        g_omo_isense_current_ma = 0u;
    }
    omo_board_sample_delay();
}

void main(void)
{
    hardware_bringup_init();
    for (;;) {
        hardware_bringup_step();
    }
}
//===========================================================
