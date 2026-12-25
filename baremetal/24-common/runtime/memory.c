#include <stddef.h>
/* 当前交叉环境无裸机libc；仅提供编译器可能生成的内存操作。 */
void *memcpy(void *restrict dst, const void *restrict src, size_t n)
{
	unsigned char *d = dst; const unsigned char *s = src;
	while (n--) *d++ = *s++;
	return dst;
}
void *memset(void *dst, int value, size_t n)
{
	unsigned char *d = dst;
	while (n--) *d++ = (unsigned char)value;
	return dst;
}
