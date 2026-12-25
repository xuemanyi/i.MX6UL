#include "irq.h"
#include "mmio.h"
struct slot { irq_callback fn; void *arg; };
static struct slot slots[160];
static uintptr_t dist, cpu;
static unsigned count;
int gic_init(void)
{
	uint32_t address;
#ifdef LAB_TEST
	address = 0x00a00000;
#else
	__asm__ volatile ("mrc p15, 4, %0, c15, c0, 0" : "=r" (address));
#endif
	dist = (address & 0xffff0000u) + 0x1000;
	cpu = (address & 0xffff0000u) + 0x2000;
	unsigned implemented = ((rd32(dist + 4) & 31u) + 1u) * 32;
	count = implemented < ARRAY_SIZE(slots) ? implemented : ARRAY_SIZE(slots);
	wr32(dist, 0);
	for (unsigned i = 0; i < implemented / 32; ++i) {
		wr32(dist + 0x180 + i * 4, UINT32_MAX);
		wr32(dist + 0x280 + i * 4, UINT32_MAX);
		wr32(dist + 0x80 + i * 4, 0);
	}
	for (unsigned i = 0; i < ARRAY_SIZE(slots); ++i) slots[i] = (struct slot){0};
	wr32(cpu + 4, 0xff); wr32(cpu + 8, 0); wr32(cpu, 1); wr32(dist, 1);
	barrier();
	return OK;
}
int gic_enable(unsigned id, bool on)
{
	if (id < 32 || id >= count || (on && !slots[id].fn)) return INVALID;
	barrier();
	wr32(dist + (on ? 0x100 : 0x180) + (id / 32) * 4, BIT(id % 32));
	barrier();
	return OK;
}
int gic_attach(unsigned id, irq_callback fn, void *context)
{
	if (id < 32 || id >= count || !fn) return INVALID;
	gic_enable(id, false);
	slots[id] = (struct slot){fn, context};
	/* 调用方保持IRQ关闭，按32位分组仅修改本中断的8位字段。 */
	unsigned shift = (id % 4) * 8;
	modify32(dist + 0x400 + (id / 4) * 4, 0xffu << shift, 0xa0u << shift);
	modify32(dist + 0x800 + (id / 4) * 4, 0xffu << shift, 1u << shift);
	modify32(dist + 0xc00 + (id / 16) * 4, 3u << ((id % 16) * 2), 0);
	return OK;
}
int gic_detach(unsigned id)
{
	int rc = gic_enable(id, false);
	if (rc) return rc;
	wr32(dist + 0x280 + (id / 32) * 4, BIT(id % 32));
	slots[id] = (struct slot){0};
	return OK;
}
void irq_dispatch(void)
{
	uint32_t ack = rd32(cpu + 0x0c);
	unsigned id = ack & 1023u;
	if (id >= 1020) return;
	if (id < count && slots[id].fn) slots[id].fn(slots[id].arg);
	else wr32(dist + 0x180 + (id / 32) * 4, BIT(id % 32));
	barrier();
	wr32(cpu + 0x10, ack);
}
void cpu_irq_enable(void)
{
	barrier();
#ifndef LAB_TEST
	__asm__ volatile ("cpsie i" ::: "memory");
#endif
}
uint32_t event_take(volatile uint32_t *counter)
{
	uint32_t flags = irq_save(), value = *counter;
	*counter = 0;
	irq_restore(flags);
	return value;
}
