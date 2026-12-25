#include "bus.h"
#include "clock.h"
#include "gpio.h"
#include "timer.h"
#include "soc.h"
#include "mmio.h"
static bool ready;
int spi_init(void)
{
	ready = false;
	clock_gate(1, 2, true); clock_gate(1, 13, true);
	const uintptr_t muxes[] = {0x020e0098, 0x020e009c, 0x020e00a0};
	for (unsigned i = 0; i < ARRAY_SIZE(muxes); ++i) {
		pin_mux(muxes[i], muxes[i] + 0x28c, 8, 0x10b1);
		wr32(0x020e0554 + 4 * i, 0);
	}
	gpio_output(GPIO1, 20, true); pin_mux(0x020e0094, 0x020e0320, 5, 0x10b0);
	modify32(CCM + 0x38, BIT(18) | (63u << 19), 0);
	wr32(ECSPI3 + 8, 0); wr32(ECSPI3 + 12, 0); wr32(ECSPI3 + 16, 0);
	wr32(ECSPI3 + 0x1c, 0);
	/* 60MHz根时钟，前分频10、后分频8，mode0，8bit一帧。 */
	wr32(ECSPI3 + 8, (7u << 20) | (9u << 12) | (3u << 8) | BIT(4) | BIT(3) | 1);
	ready = true;
	return OK;
}
static int byte_exchange(uint8_t tx, uint8_t *rx)
{
	int rc = poll32(ECSPI3 + 0x18, 1, 1, 10000);
	if (rc) return rc;
	wr32(ECSPI3 + 4, tx);
	rc = poll32(ECSPI3 + 0x18, BIT(3), BIT(3), 10000);
	if (!rc) *rx = (uint8_t)rd32(ECSPI3);
	return rc;
}
int spi_reg(uint8_t reg, uint8_t *data, size_t size, bool read)
{
	if (!ready || reg > 127 || !data || !size || size > 1024) return INVALID;
	uint8_t discard;
	gpio_write(GPIO1, 20, false);
	int rc = byte_exchange((uint8_t)(reg | (read ? 128 : 0)), &discard);
	for (size_t i = 0; i < size && !rc; ++i)
		rc = byte_exchange(read ? 0xff : data[i], read ? &data[i] : &discard);
	gpio_write(GPIO1, 20, true);
	if (rc) { wr32(ECSPI3 + 8, 0); ready = false; }
	return rc;
}
void spi_stop(void)
{
	gpio_write(GPIO1, 20, true); wr32(ECSPI3 + 8, 0); ready = false;
}
