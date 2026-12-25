#ifndef LAB_BASE_H
#define LAB_BASE_H
#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>

#define BIT(n) (UINT32_C(1) << (n))
#define ARRAY_SIZE(a) (sizeof(a) / sizeof((a)[0]))
enum status {
	OK = 0, NO_DATA = 1, INVALID = -1, TIMEOUT = -2, BUSY = -3,
	NACK = -4, ARBITRATION = -5, DEVICE = -6, OVERFLOW = -7, IO_ERROR = -8
};
#endif
