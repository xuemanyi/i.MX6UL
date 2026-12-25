#include "devices.h"
#include "bus.h"
#include "soc.h"
#include "timer.h"
int light_init(void)
{
	uint8_t mode = 4;
	int rc = i2c_reg(I2C1, 0x1e, 0, 1, &mode, 1, false);
	if (rc || (rc = sleep_ms(50))) return rc;
	mode = 3;
	if ((rc = i2c_reg(I2C1, 0x1e, 0, 1, &mode, 1, false))) return rc;
	if ((rc = i2c_reg(I2C1, 0x1e, 0, 1, &mode, 1, true))) return rc;
	return mode == 3 ? sleep_ms(120) : DEVICE;
}
int light_read(struct light_sample *out)
{
	if (!out) return INVALID;
	uint8_t data[6];
	/* 不假设AP3216C连续读自动递增，逐寄存器读取。 */
	for (unsigned i = 0; i < ARRAY_SIZE(data); ++i) {
		int rc = i2c_reg(I2C1, 0x1e, (uint16_t)(10 + i), 1, &data[i], 1, true);
		if (rc) return rc;
	}
	return light_decode(data, out);
}
