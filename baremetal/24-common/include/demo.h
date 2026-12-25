#ifndef LAB_DEMO_H
#define LAB_DEMO_H
#include "board.h"
#include "uart.h"
#include "graphics.h"
#include "mmio.h"
static inline void require(int rc, const char *where) { if (rc < 0) halt_error(where); }
static inline bool quit_requested(void)
{
	char c;
	int rc = uart_try_get(&c);
	if (rc < 0) halt_error("UART receive");
	return !rc && (c == 'q' || c == 'Q');
}
static inline void show_row(struct surface *s, unsigned row, const char *value)
{
	if (row >= s->height / 16) return;
	rectangle(s, 0, (int)(row * 16), s->width, 14, 0xffffff);
	text(s, 4, row * 16, value, 0x000080);
	barrier();
	require(uart_text(value), "UART output"); require(uart_text("\r\n"), "UART output");
}
#endif
