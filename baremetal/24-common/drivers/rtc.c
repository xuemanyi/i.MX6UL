#include "devices.h"
#include "timer.h"
#include "soc.h"
#include "mmio.h"
int rtc_init(void)
{
	modify32(SNVS + 4, BIT(31), BIT(31));
	modify32(SNVS + 0x38, 1, 1);
	return poll32(SNVS + 0x38, 1, 1, 100000);
}
int rtc_set(const struct date *d)
{
	uint32_t epoch;
	int rc = date_encode(d, &epoch);
	if (rc) return rc;
	modify32(SNVS + 0x38, 1, 0);
	if ((rc = poll32(SNVS + 0x38, 1, 0, 100000))) return rc;
	wr32(SNVS + 0x50, epoch >> 17); wr32(SNVS + 0x54, epoch << 15);
	modify32(SNVS + 0x38, 1, 1);
	return poll32(SNVS + 0x38, 1, 1, 100000);
}
int rtc_read(struct date *out)
{
	if (!out) return INVALID;
	uint32_t begin = time_us();
	for (unsigned n = 0; n < 100000; ++n) {
		uint32_t h1 = rd32(SNVS + 0x50) & 0x7fff, l1 = rd32(SNVS + 0x54);
		uint32_t h2 = rd32(SNVS + 0x50) & 0x7fff, l2 = rd32(SNVS + 0x54);
		if (h1 == h2 && l1 == l2) return date_decode((h1 << 17) | (l1 >> 15), out);
		if ((uint32_t)(time_us() - begin) >= 100000) break;
	}
	return TIMEOUT;
}
