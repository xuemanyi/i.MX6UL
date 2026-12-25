#include "timer.h"
#include "clock.h"
#include "mmio.h"
#include "soc.h"
static bool running;
int early_poll(uintptr_t a, uint32_t mask, uint32_t expected)
{
	for (unsigned n = 0; n < 1000000; ++n)
		if ((rd32(a) & mask) == expected) return OK;
	return TIMEOUT;
}
uint32_t time_us(void) { return rd32(GPT1 + 0x24); }
int gpt_init(void)
{
	running = false;
	clock_gate(1, 10, true); clock_gate(1, 11, true);
	wr32(GPT1, BIT(15));
	int rc = early_poll(GPT1, BIT(15), 0);
	if (rc) return rc;
	wr32(GPT1 + 4, 23);
	wr32(GPT1 + 0x0c, 0);
	wr32(GPT1, BIT(9) | BIT(6) | 1u);
	uint32_t initial = time_us();
	for (unsigned n = 0; n < 1000000; ++n) {
		if (time_us() != initial) { running = true; return OK; }
	}
	wr32(GPT1, 0);
	return TIMEOUT;
}
int poll32(uintptr_t a, uint32_t mask, uint32_t expected, uint32_t us)
{
	if (!running || !us || us >= BIT(31)) return INVALID;
	uint32_t begin = time_us();
	/* 次数上限兜底GPT停摆；不能把该上限解释为物理微秒。 */
	for (unsigned n = 0; n < 4000000; ++n) {
		if ((rd32(a) & mask) == expected) return OK;
		if ((uint32_t)(time_us() - begin) >= us) return TIMEOUT;
	}
	return TIMEOUT;
}
int sleep_us(uint32_t us)
{
	if (!running || us >= BIT(31)) return INVALID;
	uint32_t begin = time_us();
	for (unsigned n = 0; n < 4000000; ++n)
		if ((uint32_t)(time_us() - begin) >= us) return OK;
	return TIMEOUT;
}
int sleep_ms(uint32_t ms)
{
	while (ms--) { int rc = sleep_us(1000); if (rc) return rc; }
	return OK;
}
