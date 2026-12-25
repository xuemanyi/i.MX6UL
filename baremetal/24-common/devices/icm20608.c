#include "devices.h"
#include "bus.h"
#include "timer.h"
int motion_init(void)
{
	uint8_t value = 0x80;
	int rc = spi_reg(0x6b, &value, 1, false);
	if (rc || (rc = sleep_ms(50))) return rc;
	value = 1;
	if ((rc = spi_reg(0x6b, &value, 1, false)) || (rc = sleep_ms(50))) return rc;
	if ((rc = spi_reg(0x75, &value, 1, true))) return rc;
	if (value != 0xaf && value != 0xae) return DEVICE;
	/* 满量程±16g/±2000dps，与整数换算保持一致。 */
	static const uint8_t setup[][2] = {{0x1b,24},{0x1c,24},{0x19,0},{0x1a,4},{0x1d,4},{0x6c,0},{0x23,0},{0x1e,0}};
	for (unsigned i = 0; i < ARRAY_SIZE(setup); ++i) {
		value = setup[i][1];
		if ((rc = spi_reg(setup[i][0], &value, 1, false))) return rc;
	}
	return OK;
}
int motion_read(struct motion_sample *out)
{
	if (!out) return INVALID;
	uint8_t data[14];
	int rc = spi_reg(0x3b, data, sizeof(data), true);
	return rc ? rc : motion_decode(data, out);
}
