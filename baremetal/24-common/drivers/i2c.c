#include "bus.h"
#include "clock.h"
#include "mmio.h"
#include "soc.h"
#include "timer.h"
enum { ENABLE = 128, MASTER = 32, TRANSMIT = 16, TX_NACK = 8, RESTART = 4 };
enum { BUS_ACTIVE = 32, LOST = 16, COMPLETE = 2, NO_ACK = 1 };
static bool bus_valid(uintptr_t b) { return b == I2C1 || b == I2C2; }
static int wait_flag(uintptr_t b, unsigned mask, unsigned expected)
{
	uint32_t begin = time_us();
	for (unsigned n = 0; n < 1000000; ++n) {
		uint16_t s = rd16(b + 12);
		if (s & LOST) return ARBITRATION;
		if ((s & mask) == expected) return OK;
		if ((uint32_t)(time_us() - begin) >= 10000) break;
	}
	return TIMEOUT;
}
int i2c_init(uintptr_t b)
{
	if (!bus_valid(b)) return INVALID;
	clock_gate(2, b == I2C1 ? 3 : 4, true);
	uintptr_t mux = b == I2C1 ? 0x020e00b4 : 0x020e00bc;
	uintptr_t select = b == I2C1 ? 0x020e05a4 : 0x020e05ac;
	pin_mux(mux, mux + 0x28c, 0x12, 0xf8b0);
	pin_mux(mux + 4, mux + 0x290, 0x12, 0xf8b0);
	wr32(select, b == I2C1 ? 1 : 2); wr32(select + 4, 2);
	wr16(b + 8, 0); wr16(b + 4, 0x15); wr16(b + 12, 0); wr16(b + 8, ENABLE);
	return OK; /* PERCLK 24MHz / 640，实际37.5kHz。 */
}
void i2c_stop(uintptr_t b)
{
	if (bus_valid(b)) wr16(b + 8, 0);
}
static int send(uintptr_t b, uint8_t value)
{
	wr16(b + 12, 0); wr16(b + 16, value);
	int rc = wait_flag(b, COMPLETE, COMPLETE);
	if (!rc && (rd16(b + 12) & NO_ACK)) rc = NACK;
	wr16(b + 12, 0);
	return rc;
}
int i2c_reg(uintptr_t b, uint8_t address, uint16_t reg, unsigned reg_size,
	    uint8_t *data, size_t size, bool read)
{
	if (!bus_valid(b) || address > 127 || !data || !size || size > 1024 ||
	    (reg_size != 1 && reg_size != 2) || (reg_size == 1 && reg > 255)) return INVALID;
	/* 起始前BUSY属于现有事务，不能贸然产生STOP。 */
	int rc = wait_flag(b, BUS_ACTIVE, 0);
	if (rc) return rc;
	wr16(b + 12, 0); wr16(b + 8, ENABLE | MASTER | TRANSMIT);
	if ((rc = wait_flag(b, BUS_ACTIVE, BUS_ACTIVE))) goto finish;
	if ((rc = send(b, (uint8_t)(address * 2)))) goto finish;
	if (reg_size == 2 && (rc = send(b, (uint8_t)(reg >> 8)))) goto finish;
	if ((rc = send(b, (uint8_t)reg))) goto finish;
	if (!read) {
		for (size_t i = 0; i < size && !rc; ++i) rc = send(b, data[i]);
	} else {
		wr16(b + 8, ENABLE | MASTER | TRANSMIT | RESTART);
		if ((rc = send(b, (uint8_t)(address * 2 + 1)))) goto finish;
		wr16(b + 8, ENABLE | MASTER | (size == 1 ? TX_NACK : 0));
		(void)rd16(b + 16); /* dummy read启动接收。 */
		for (size_t i = 0; i < size; ++i) {
			if ((rc = wait_flag(b, COMPLETE, COMPLETE))) break;
			wr16(b + 12, 0);
			if (i + 2 == size) wr16(b + 8, ENABLE | MASTER | TX_NACK);
			if (i + 1 == size) wr16(b + 8, ENABLE | TX_NACK);
			data[i] = (uint8_t)rd16(b + 16);
		}
	}
finish:
	if (rc == ARBITRATION) {
		/* 已失去主机身份，不能发STOP干扰获胜者。 */
		wr16(b + 8, 0); wr16(b + 12, 0); wr16(b + 8, ENABLE);
	} else {
		wr16(b + 8, ENABLE);
		int end = wait_flag(b, BUS_ACTIVE, 0);
		if (!rc) rc = end;
		wr16(b + 12, 0);
	}
	return rc;
}
