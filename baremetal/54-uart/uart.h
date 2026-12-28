#ifndef UART_H
#define UART_H

#include <stdint.h>

/* 板级时钟和引脚配置完成后调用。软复位轮询超时返回 -1，成功返回 0。 */
int uart_init(void);

/* 初始化成功后使用。无数据时一直轮询，返回值 0 也是合法数据。 */
uint8_t uart_getc(void);
/* 阻塞到可以写入发送寄存器。返回时最后一个停止位可能仍在传输。 */
void uart_putc(uint8_t byte);
/* str 必须指向可读的 NUL 结尾字符串。同步发送到 NUL 前，不追加换行。 */
void uart_puts(const char *str);

#endif
