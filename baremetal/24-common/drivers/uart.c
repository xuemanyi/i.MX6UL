#include "uart.h"
#include "clock.h"
#include "timer.h"
#include "soc.h"
#include "mmio.h"
static bool ready, skip_lf;
int uart_init(void)
{
	ready = false; skip_lf = false;
	clock_gate(5, 12, true);
	pin_mux(0x020e0084, 0x020e0310, 0, 0x10b0);
	pin_mux(0x020e0088, 0x020e0314, 0, 0x10b0);
	wr32(0x020e0624, 3);
	modify32(CCM + 0x24, BIT(6) | 63u, 0);
	wr32(UART1 + 0x80, 0); wr32(UART1 + 0x84, 0);
	int rc = poll32(UART1 + 0x84, 1, 1, 10000);
	if (rc) return rc;
	wr32(UART1 + 0x84, BIT(14)|BIT(5)|BIT(2)|BIT(1)|1);
	wr32(UART1 + 0x88, BIT(2)); wr32(UART1 + 0x90, 5u << 7);
	wr32(UART1 + 0xa4, 71); wr32(UART1 + 0xa8, 3124); wr32(UART1 + 0x80, 1);
	ready = true;
	return OK;
}
int uart_put(char byte)
{
	if (!ready) return INVALID;
	int rc = poll32(UART1 + 0x98, BIT(3), BIT(3), 100000);
	if (!rc) wr32(UART1 + 0x40, (uint8_t)byte);
	return rc;
}
int uart_text(const char *s)
{
	if (!s) return INVALID;
	while (*s) { int rc = uart_put(*s++); if (rc) return rc; }
	return OK;
}
int uart_try_get(char *byte)
{
	if (!byte || !ready) return INVALID;
	if (!(rd32(UART1 + 0x98) & 1)) return NO_DATA;
	uint32_t v = rd32(UART1);
	if (v & (15u << 10)) return IO_ERROR;
	*byte = (char)(v & 255);
	return OK;
}
int uart_line(char *out, size_t cap)
{
	if (!out || cap < 2) return INVALID;
	size_t used = 0; bool excess = false;
	for (;;) {
		char c; int rc = uart_try_get(&c);
		if (rc == NO_DATA) continue;
		if (rc) { out[0] = 0; return rc; }
		if (skip_lf) { skip_lf = false; if (c == '\n') continue; }
		if (c == '\r' || c == '\n') {
			skip_lf = c == '\r'; out[used] = 0;
			return excess ? OVERFLOW : OK;
		}
		if (excess) continue;
		if (c == '\b' || c == 127) { if (used) --used; continue; }
		if (used + 1 == cap) excess = true;
		else out[used++] = c;
	}
}
