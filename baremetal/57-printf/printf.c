#include <stdarg.h>
#include "printf.h"
#include "uart.h"

/*
 * 32 位无符号数最多占 10 个十进制位或 8 个十六进制位。
 * 先保存低位再倒序发送，不需要整行输出缓冲区或 NUL 终止符。
 */
static int print_unsigned(unsigned int value, unsigned int base)
{
	char digits[10];
	int count = 0;
	int i;

	do {
		digits[count++] = "0123456789abcdef"[value % base];
		value /= base;
	} while (value);

	for (i = count; i > 0; --i)
		uart_putc(digits[i - 1]);

	return count;
}

static int print_decimal(int value)
{
	if (value >= 0)
		return print_unsigned(value, 10);

	/* 先转无符号再做减法，避免对 INT_MIN 直接取负。 */
	uart_putc('-');
	return 1 + print_unsigned(0U - (unsigned int)value, 10);
}

int uart_printf(const char *fmt, ...)
{
	va_list args;
	const char *str;
	int count = 0;

	va_start(args, fmt);
	for (; *fmt; ++fmt) {
		if (*fmt != '%') {
			uart_putc(*fmt);
			++count;
			continue;
		}

		switch (*++fmt) {
		case 'd':
			count += print_decimal(va_arg(args, int));
			break;
		case 'u':
		case 'x':
			count += print_unsigned(va_arg(args, unsigned int),
						*fmt == 'u' ? 10 : 16);
			break;
		case 'c':
			/* 可变参数中的 char 会先提升为 int。 */
			uart_putc(va_arg(args, int));
			++count;
			break;
		case 's':
			str = va_arg(args, const char *);
			while (*str) {
				uart_putc(*str++);
				++count;
			}
			break;
		case '%':
			uart_putc('%');
			++count;
			break;
		default:
			/* 未知格式或末尾孤立的百分号都不能继续取参数。 */
			count = -1;
			goto out;
		}
	}
out:
	va_end(args);
	return count;
}
