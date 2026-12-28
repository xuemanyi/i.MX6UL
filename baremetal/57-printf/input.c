#include <stddef.h>
#include "input.h"
#include "uart.h"

#define LINE_CAPACITY 1024U

static const char *skip_spaces(const char *p)
{
	while (*p == ' ' || *p == '\t')
		++p;
	return p;
}

/*
 * 按符号直接累加，负数始终向负方向增长，允许解析 -2147483648。
 * 两次运算分别检查溢出，失败时不提交部分结果。
 */
static const char *parse_int(const char *p, int *out)
{
	bool negative = *p == '-';
	int value = 0;

	if (negative || *p == '+')
		++p;
	if (*p < '0' || *p > '9')
		return NULL;

	do {
		int digit = *p++ - '0';

		if (__builtin_mul_overflow(value, 10, &value) ||
		    __builtin_add_overflow(value, negative ? -digit : digit, &value))
			return NULL;
	} while (*p >= '0' && *p <= '9');

	*out = value;
	return p;
}

enum input_status read_pair(bool *skip_lf, int *first, int *second)
{
	char line[LINE_CAPACITY];
	unsigned int length = 0;
	bool overflow = false;
	const char *p;
	int a, b;

	for (;;) {
		uint8_t byte = uart_getc();

		/* CR 到达立即提交，下一次读取时再吞掉可能紧随的 LF。 */
		if (*skip_lf && byte == '\n') {
			*skip_lf = false;
			continue;
		}
		*skip_lf = byte == '\r';
		if (byte == '\r' || byte == '\n')
			break;
		if (overflow)
			continue;

		if (byte == '\b' || byte == 0x7f) {
			if (length) {
				--length;
				uart_puts("\b \b");
			}
			continue;
		}

		/* 为行尾 NUL 预留一字节，溢出后整行拒收。 */
		if (length == sizeof(line) - 1) {
			overflow = true;
			continue;
		}

		/* 输入中的 NUL 不能截断字符串并隐藏后续非法内容。 */
		line[length++] = byte ? byte : '?';
		uart_putc(byte);
	}

	if (overflow)
		return INPUT_TOO_LONG;
	line[length] = '\0';

	p = parse_int(skip_spaces(line), &a);
	if (!p || (*p != ' ' && *p != '\t'))
		return INPUT_INVALID;
	p = parse_int(skip_spaces(p), &b);
	if (!p || *skip_spaces(p))
		return INPUT_INVALID;

	*first = a;
	*second = b;
	return INPUT_OK;
}
