#include "timer.h"
#include "clock.h"
#include "mmio.h"
#include "soc.h"
void epit_stop(void) { modify32(EPIT1, BIT(0) | BIT(2), 0); epit_ack(); }
void epit_ack(void) { wr32(EPIT1 + 4, 1); }
int epit_config(uint32_t us, bool periodic)
{
	if (!us || us >= BIT(31)) return INVALID;
	clock_gate(1, 6, true);
	wr32(EPIT1, BIT(16));
	int rc = early_poll(EPIT1, BIT(16), 0);
	if (rc) return rc;
	wr32(EPIT1 + 8, us);
	wr32(EPIT1 + 0x0c, 0);
	epit_ack();
	wr32(EPIT1, BIT(24) | (23u << 4) | BIT(1) | (periodic ? BIT(3) : 0));
	return OK;
}
void epit_start(void) { epit_ack(); modify32(EPIT1, BIT(2)|BIT(0), BIT(2)|BIT(0)); }
