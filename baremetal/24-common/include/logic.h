#ifndef LAB_LOGIC_H
#define LAB_LOGIC_H
#include "base.h"
struct debounce { bool candidate, stable; uint32_t since; };
void debounce_init(struct debounce *d, bool initial, uint32_t now);
/* 返回 1 按下、2 释放、0 无事件；20 ms 稳定，支持时间回绕。 */
int debounce_update(struct debounce *d, bool down, uint32_t now);
/* 有限格式：d/u/x/s/c/%，无宽度和浮点；失败也保证非零容量 NUL 结尾。 */
int format(char *out, size_t capacity, const char *fmt, ...);
int parse_pair(const char *line, int32_t *a, int32_t *b);
int sum_checked(int32_t a, int32_t b, int32_t *sum);
struct date { unsigned year, month, day, hour, minute, second; };
int date_encode(const struct date *d, uint32_t *epoch);
int date_decode(uint32_t epoch, struct date *d);
struct light_sample { uint32_t ir, als, proximity; };
int light_decode(const uint8_t bytes[6], struct light_sample *out);
struct motion_sample { int32_t raw[7], x100[7]; };
int motion_decode(const uint8_t bytes[14], struct motion_sample *out);
struct contacts { unsigned count; uint16_t x[5], y[5]; uint8_t id[5]; };
int contacts_decode(bool goodix, const uint8_t *bytes, size_t size,
		    unsigned count, unsigned width, unsigned height, struct contacts *out);
#endif
