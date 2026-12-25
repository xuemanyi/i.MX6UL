#include "clock.h"
#include "mmio.h"
#include "soc.h"
#include "timer.h"

int clock_gate(unsigned bank, unsigned field, bool on)
{
	if (bank > 6 || field > 15)
		return INVALID;
	uint32_t saved = irq_save();
	modify32(CCM + 0x68 + bank * 4, 3u << (field * 2), on ? 3u << (field * 2) : 0);
	irq_restore(saved);
	return OK;
}

void pin_mux(uintptr_t mux, uintptr_t pad, unsigned mode, uint32_t electrical)
{
	clock_gate(2, 7, true);
	wr32(pad, electrical);
	wr32(mux, mode);
}

int clock_run(void)
{
	/* 只接受原板ROM时钟前提，PLL2/PFD保持不变，避免扰动DDR。 */
	if ((rd32(ANALOG + 0x30) & (BIT(31)|BIT(16)|BIT(13)|BIT(12)|1u)) !=
	    (BIT(31)|BIT(13)|1u) ||
	    (rd32(ANALOG + 0x10) & (BIT(31)|BIT(16)|BIT(13)|3u)) != (BIT(31)|BIT(13)) ||
	    (rd32(ANALOG + 0x100) & (BIT(23)|(63u << 16))) != (24u << 16) ||
	    (rd32(CCM + 0x14) & (7u << 10)) != (2u << 10))
		return DEVICE;
	modify32(CCM + 0x0c, BIT(8), 0);
	modify32(CCM + 0x0c, BIT(2), BIT(2));
	wr32(ANALOG, BIT(13) | 44u);
	int rc = early_poll(ANALOG, BIT(31), BIT(31));
	if (rc) return rc; /* 失败时停留在旁路，调用者不能继续使用目标频率。 */
	modify32(CCM + 0x10, 7, 0);
	if ((rc = early_poll(CCM + 0x48, BIT(16), 0))) return rc;
	modify32(CCM + 0x0c, BIT(2), 0);
	modify32(CCM + 0x18, 3u << 18, 1u << 18);
	modify32(CCM + 0x14, BIT(25), 0);
	if ((rc = early_poll(CCM + 0x48, BIT(5), 0))) return rc;
	modify32(CCM + 0x14, 3u << 8, 1u << 8);
	modify32(CCM + 0x1c, BIT(6) | 63u, BIT(6));
	return OK;
}
