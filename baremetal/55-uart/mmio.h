#ifndef MMIO_H
#define MMIO_H

#include <stdint.h>

#define REG32(addr) (*(volatile uint32_t *)(addr))
#define BIT(n)      (1U << (n))

#endif
