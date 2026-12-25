#include "logic.h"
static bool leap(unsigned y) { return y % 4 == 0 && (y % 100 != 0 || y % 400 == 0); }
static unsigned days_in(unsigned y, unsigned m)
{
	static const uint8_t lengths[] = {31,28,31,30,31,30,31,31,30,31,30,31};
	return lengths[m - 1] + (m == 2 && leap(y));
}
int date_encode(const struct date *d, uint32_t *epoch)
{
	if (!d || !epoch || d->year < 1970 || d->year > 2106 ||
	    d->month < 1 || d->month > 12 || !d->day ||
	    d->day > days_in(d->year, d->month) || d->hour > 23 || d->minute > 59 || d->second > 59)
		return INVALID;
	uint32_t days = d->day - 1;
	for (unsigned y = 1970; y < d->year; ++y) days += 365 + leap(y);
	for (unsigned m = 1; m < d->month; ++m) days += days_in(d->year, m);
	uint32_t tail = d->hour * 3600 + d->minute * 60 + d->second;
	if (days > (UINT32_MAX - tail) / 86400) return OVERFLOW;
	*epoch = days * 86400 + tail;
	return OK;
}
int date_decode(uint32_t epoch, struct date *out)
{
	if (!out) return INVALID;
	struct date d = {1970, 1, 1, 0, 0, 0};
	uint32_t days = epoch / 86400, tail = epoch % 86400;
	while (days >= 365u + leap(d.year)) days -= 365u + leap(d.year++);
	while (days >= days_in(d.year, d.month)) { days -= days_in(d.year, d.month); ++d.month; }
	d.day += days; d.hour = tail / 3600; d.minute = tail / 60 % 60; d.second = tail % 60;
	*out = d;
	return OK;
}
