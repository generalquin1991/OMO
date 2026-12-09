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

void omo_uart_write_u16(uint16_t value)
{
    char digits[5];
    uint8_t count = 0;

    do {
        digits[count++] = (char)('0' + (value % 10u));
        value /= 10u;
    } while (value != 0u && count < 5u);

    while (count != 0u) {
        omo_uart_write_byte((uint8_t)digits[--count]);
    }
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
void omo_log_begin(uint8_t level, const char *tag)
{
    char level_ch;

    if (level == OMO_LOG_ERROR) {
        level_ch = 'E';
    } else if (level == OMO_LOG_WARN) {
        level_ch = 'W';
    } else if (level == OMO_LOG_INFO) {
        level_ch = 'I';
    } else if (level == OMO_LOG_DEBUG) {
        level_ch = 'D';
    } else {
        level_ch = 'V';
    }

    omo_uart_write_byte('[');
    omo_uart_write_byte((uint8_t)level_ch);
    omo_uart_write_byte('/');
    omo_uart_write_text(tag);
    omo_uart_write_text("] ");
}

void omo_log_write(uint8_t level, const char *tag, const char *message)
{
    omo_log_begin(level, tag);
    omo_uart_write_text(message);
    omo_uart_write_crlf();
}
