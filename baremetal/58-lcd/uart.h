#ifndef UART_H
#define UART_H

#include <stdint.h>

/**
 * uart_init() - 将 UART1 配置为 115200 8N1
 *
 * Context: 板级时钟和引脚就绪后，由裸机主循环独占控制器。
 * Return: 成功返回 0，软复位轮询超时返回 -1。
 */
int uart_init(void);

/**
 * uart_getc() - 等待并取走一个接收字节
 *
 * Context: 初始化成功后调用，无超时，轮询期间占用 CPU。
 * Return: 接收项的低 8 位，包括零字节，不返回硬件错误标志。
 */
uint8_t uart_getc(void);

/**
 * uart_putc() - 等待前一字节发完并写入发送寄存器
 * @byte: 待发送的原始字节
 *
 * Context: 初始化成功后同步轮询，返回时本字节可能仍在发送。
 */
void uart_putc(uint8_t byte);

/**
 * uart_puts() - 同步发送字符串，不添加换行
 * @str: 非空指针，指向调用期间可读且以 NUL 结尾的字符串
 */
void uart_puts(const char *str);

#endif
