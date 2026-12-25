#ifndef LAB_UART_H
#define LAB_UART_H
#include "base.h"
int uart_init(void);
int uart_put(char byte);
int uart_text(const char *text);
/* 非阻塞：无数据返回 NO_DATA；有效字符通过 byte 返回。 */
int uart_try_get(char *byte);
int uart_line(char *buffer, size_t capacity);
#endif
