#ifndef LAB_MMIO_H
#define LAB_MMIO_H
#include "base.h"
#ifdef LAB_TEST
uint32_t rd32(uintptr_t address);
void wr32(uintptr_t address, uint32_t value);
uint16_t rd16(uintptr_t address);
void wr16(uintptr_t address, uint16_t value);
uint32_t irq_save(void);
void irq_restore(uint32_t state);
void barrier(void);
#else
static inline uint32_t rd32(uintptr_t a) { return *(volatile uint32_t *)a; }
static inline void wr32(uintptr_t a, uint32_t v) { *(volatile uint32_t *)a = v; }
static inline uint16_t rd16(uintptr_t a) { return *(volatile uint16_t *)a; }
static inline void wr16(uintptr_t a, uint16_t v) { *(volatile uint16_t *)a = v; }
static inline uint32_t irq_save(void)
{
	uint32_t flags;
	__asm__ volatile ("mrs %0, cpsr\n\tcpsid i" : "=r" (flags) :: "memory");
	return flags;
}
static inline void irq_restore(uint32_t flags)
{
	__asm__ volatile ("msr cpsr_c, %0" :: "r" (flags) : "memory");
}
static inline void barrier(void) { __asm__ volatile ("dsb sy" ::: "memory"); }
#endif
/* 仅适用于普通 RW 寄存器，W1C 和 SET/CLR 寄存器必须直接写。 */
static inline void modify32(uintptr_t a, uint32_t mask, uint32_t value)
{
	wr32(a, (rd32(a) & ~mask) | (value & mask));
}
#endif
