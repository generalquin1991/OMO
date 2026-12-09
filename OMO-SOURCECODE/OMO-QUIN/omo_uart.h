#ifndef OMO_UART_H
#define OMO_UART_H

#include <stdint.h>

void omo_uart_init(void);
void omo_uart_write_byte(uint8_t value);
void omo_uart_write_text(const char *text);
void omo_uart_write_u16(uint16_t value);
/* Prints value_x10 / 10 with one decimal, e.g. 79 -> "7.9". */
void omo_uart_write_u16_x10(uint16_t value_x10);
void omo_uart_write_hex4(uint16_t value);
void omo_uart_write_crlf(void);

#endif
