#ifndef UART_H
#define UART_H

#include <stdint.h>

/* 板级时钟和引脚配置完成后调用。软复位轮询超时返回 -1，成功返回 0。 */
int uart_init(void);

/* 阻塞式单字节收发。uart_puts 发送以 NUL 结尾的字符串，不追加换行。 */
uint8_t uart_getc(void);
void uart_putc(uint8_t byte);
void uart_puts(const char *str);

#endif
