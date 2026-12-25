#include "devices.h"
#include "bus.h"
#include "gpio.h"
#include "clock.h"
#include "timer.h"
#include "soc.h"
static int reset_panel(bool goodix)
{
	gpio_output(GPIO5, 9, false);
	gpio_output(GPIO1, 9, goodix);
	int rc = sleep_ms(20);
	if (rc) return rc;
	gpio_write(GPIO5, 9, true);
	if ((rc = sleep_ms(10))) return rc;
	if (goodix) gpio_write(GPIO1, 9, false);
	if ((rc = sleep_ms(50))) return rc;
	gpio_input(GPIO1, 9);
	return sleep_ms(goodix ? 50 : 200);
}
int touch_init(struct touch *t, unsigned width, unsigned height)
{
	if (!t || !width || !height || width > 1366 || height > 800) return INVALID;
	*t = (struct touch){0};
	clock_gate(1, 15, true); clock_gate(1, 13, true);
	pin_mux(0x020e0080, 0x020e030c, 5, 0x10b0);
	pin_mux(0x0229002c, 0x02290070, 5, 0x10b0);
	int rc = reset_panel(true);
	if (rc) return rc;
	uint8_t id[4];
	rc = i2c_reg(I2C2, 0x14, 0x8140, 2, id, 4, true);
	if (!rc && ((id[0] == '9' && id[1] >= '0' && id[1] <= '9') ||
	    (id[0] == '1' && id[1] == '1' && id[2] == '5' && id[3] == '8'))) {
		*t = (struct touch){true, true, 0x14, width, height}; return OK;
	}
	if ((rc = reset_panel(false))) return rc;
	if ((rc = i2c_reg(I2C2, 0x38, 0xa3, 1, id, 1, true))) return rc;
	if (!id[0] || id[0] == 255) return DEVICE;
	uint8_t zero = 0;
	if ((rc = i2c_reg(I2C2, 0x38, 0, 1, &zero, 1, false)) ||
	    (rc = i2c_reg(I2C2, 0x38, 0xa4, 1, &zero, 1, false))) return rc;
	*t = (struct touch){false, true, 0x38, width, height};
	return OK;
}
int touch_read(struct touch *t, struct contacts *out)
{
	if (!t || !t->ready || !out) return INVALID;
	uint8_t status, data[40], zero = 0;
	int rc = i2c_reg(I2C2, t->address, t->goodix ? 0x814e : 2, t->goodix ? 2 : 1, &status, 1, true);
	if (rc) return rc;
	if (t->goodix && !(status & 128)) return NO_DATA;
	unsigned n = status & 15, bytes = n * (t->goodix ? 8 : 6);
	struct contacts sample;
	if (n > 5) rc = DEVICE;
	else {
		if (n) rc = i2c_reg(I2C2, t->address, t->goodix ? 0x814f : 3,
				   t->goodix ? 2 : 1, data, bytes, true);
		if (rc) return rc; /* 传输失败保留Goodix ready，以便调用者重试。 */
		rc = contacts_decode(t->goodix, data, bytes, n, t->width, t->height, &sample);
	}
	/* 必须先读/解析，再清ready；坏帧也清除，以便设备发布下一帧。 */
	if (t->goodix) {
		int ack = i2c_reg(I2C2, t->address, 0x814e, 2, &zero, 1, false);
		if (ack) return ack;
	}
	if (!rc) *out = sample;
	return rc;
}
