#include "logic.h"
void debounce_init(struct debounce *d, bool initial, uint32_t now)
{
	if (d) *d = (struct debounce){initial, initial, now};
}
int debounce_update(struct debounce *d, bool down, uint32_t now)
{
	if (!d) return INVALID;
	if (down != d->candidate) { d->candidate = down; d->since = now; }
	if (down == d->stable || (uint32_t)(now - d->since) < 20000) return 0;
	d->stable = down;
	return down ? 1 : 2;
}
static bool space(char c) { return c == ' ' || c == '\t'; }
static int integer(const char **cursor, int32_t *out)
{
	const char *s = *cursor;
	while (space(*s)) ++s;
	bool minus = *s == '-';
	if (minus || *s == '+') ++s;
	if (*s < '0' || *s > '9') return INVALID;
	uint32_t number = 0, limit = minus ? UINT32_C(2147483648) : INT32_MAX;
	do {
		unsigned digit = (unsigned)(*s++ - '0');
		if (number > (limit - digit) / 10) return OVERFLOW;
		number = number * 10 + digit;
	} while (*s >= '0' && *s <= '9');
	*out = minus ? (number == UINT32_C(2147483648) ? INT32_MIN : -(int32_t)number) : (int32_t)number;
	*cursor = s;
	return OK;
}
int parse_pair(const char *line, int32_t *a, int32_t *b)
{
	if (!line || !a || !b || a == b) return INVALID;
	int32_t first, second;
	int rc = integer(&line, &first);
	if (rc) return rc;
	if (!space(*line)) return INVALID;
	if ((rc = integer(&line, &second))) return rc;
	while (space(*line)) ++line;
	if (*line) return INVALID;
	*a = first; *b = second;
	return OK;
}
int sum_checked(int32_t a, int32_t b, int32_t *sum)
{
	if (!sum) return INVALID;
	if ((b > 0 && a > INT32_MAX - b) || (b < 0 && a < INT32_MIN - b)) return OVERFLOW;
	*sum = a + b;
	return OK;
}
