#include "SYSCFG.h"
#include "omo_uart.h"
#include "omo_log.h"
#include "menu.h"

void omo_uart_init(void)
{
    /* PA6 is SYS_TX / UART_TX. PA7 is NTC_COM_ANA, so RX stays disabled. */
    TRISA &= 0B10111111; /* PA6 configured as TX output. */
    PCKEN |= 0B00100000;
    URIER = 0;
    URLCR = 0B00000001; /* 8-bit data, one stop bit, no parity. */
    URMCR = 0B00010000; /* TXEN=1, RXEN=0, asynchronous TX only. */
    URDLH = 0;
    URDLL = OMO_UART_BAUD_DIVISOR;
    INTCON = 0;
}

void omo_uart_write_byte(uint8_t value)
{
    while (!TXEF) {
        ;
    }
    URDATAL = value;
}

void omo_uart_write_text(const char *text)
{
    while (*text != '\0') {
        omo_uart_write_byte((uint8_t)*text);
        text++;
    }
}

/* Decimal output by repeated subtraction: avoids the 16-bit divide/modulo library. */
static uint8_t g_omo_uart_digit_started;

static uint16_t write_digit(uint16_t value, uint16_t place)
{
    uint8_t digit = '0';

    while (value >= place) {
        value -= place;
        digit++;
    }
    if (digit != '0' || g_omo_uart_digit_started) {
        omo_uart_write_byte(digit);
        g_omo_uart_digit_started = 1u;
    }
    return value;
}

static uint16_t write_upper_digits(uint16_t value)
{
    g_omo_uart_digit_started = 0u;
    value = write_digit(value, 10000u);
    value = write_digit(value, 1000u);
    return write_digit(value, 100u);
}

void omo_uart_write_u16(uint16_t value)
{
    value = write_digit(write_upper_digits(value), 10u);
    omo_uart_write_byte((uint8_t)('0' + value));
}

void omo_uart_write_u16_x10(uint16_t value_x10)
{
    value_x10 = write_upper_digits(value_x10);
    g_omo_uart_digit_started = 1u;
    value_x10 = write_digit(value_x10, 10u);
    omo_uart_write_byte('.');
    omo_uart_write_byte((uint8_t)('0' + value_x10));
}

void omo_uart_write_hex4(uint16_t value)
{
    uint8_t shift;
    uint8_t digit;

    for (shift = 12u; ; shift = (uint8_t)(shift - 4u)) {
        digit = (uint8_t)((value >> shift) & 0x0Fu);
        omo_uart_write_byte((uint8_t)(digit < 10u ? '0' + digit : 'A' + digit - 10u));
        if (shift == 0u) {
            break;
        }
    }
}

void omo_uart_write_crlf(void)
{
    omo_uart_write_byte('\r');
    omo_uart_write_byte('\n');
}

/* Log functions live with UART TX so FMD always links them; API is omo_log.h. */
void omo_log_begin(char level_ch, const char *tag)
{
    omo_uart_write_byte('[');
    omo_uart_write_byte((uint8_t)level_ch);
    omo_uart_write_byte('/');
    omo_uart_write_text(tag);
    omo_uart_write_text("] ");
}

void omo_log_write(char level_ch, const char *tag, const char *message)
{
    omo_log_begin(level_ch, tag);
    omo_uart_write_text(message);
    omo_uart_write_crlf();
}
