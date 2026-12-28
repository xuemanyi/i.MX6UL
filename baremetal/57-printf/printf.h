#ifndef UART_PRINTF_H
#define UART_PRINTF_H

/**
 * uart_printf() - 通过 UART1 逐字节输出格式化文本
 * @fmt: 非空指针，指向可信的 NUL 结尾格式串
 * @...: 与格式匹配的参数，字符串须非空且以 NUL 结尾
 *
 * 支持带符号十进制、无符号十进制、小写十六进制、字符、字符串及百分号。
 * 不解析宽度和精度，单次调用的输出长度须能用 int 表示。
 * Context: 在 UART1 初始化成功后由主循环独占调用，阻塞发送。
 * Return: 已提交的字节数。遇到不支持的格式返回 -1，已发送的前缀保留。
 */
int uart_printf(const char *fmt, ...) __attribute__((format(printf, 1, 2)));

#endif
