#include "logic.h"
#include <stdarg.h>
/* 当前环境无裸机libc，提供有限格式实现；不模仿完整printf接口。 */
struct writer { char *out; size_t cap, used; int error; };
static void put(struct writer *w, char c)
{
	if (w->used + 1 < w->cap) w->out[w->used++] = c;
	else w->error = OVERFLOW;
}
static void unsigned_number(struct writer *w, uint32_t value, unsigned radix)
{
	char digits[32]; unsigned n = 0;
	do { unsigned d = value % radix; digits[n++] = "0123456789abcdef"[d]; value /= radix; } while (value);
	while (n) put(w, digits[--n]);
}
int format(char *out, size_t capacity, const char *fmt, ...)
{
	if (!out || !capacity || !fmt) return INVALID;
	struct writer w = {out, capacity, 0, OK};
	va_list args;
	va_start(args, fmt);
	while (*fmt && !w.error) {
		char c = *fmt++;
		if (c != '%') { put(&w, c); continue; }
		c = *fmt++;
		switch (c) {
		case '%': put(&w, '%'); break;
		case 'c': put(&w, (char)va_arg(args, int)); break;
		case 's': {
			const char *s = va_arg(args, const char *);
			if (!s) { w.error = INVALID; break; }
			while (*s && !w.error) put(&w, *s++);
			break;
		}
		case 'd': {
			int value = va_arg(args, int);
			if (value < 0) put(&w, '-');
			unsigned_number(&w, value < 0 ? 0u - (uint32_t)value : (uint32_t)value, 10);
			break;
		}
		case 'u': case 'x': unsigned_number(&w, va_arg(args, unsigned), c == 'x' ? 16 : 10); break;
		default: w.error = INVALID; break;
		}
	}
	va_end(args);
	out[w.used] = 0;
	return w.error ? w.error : (int)w.used;
}
