#include "demo.h"
#include "clock.h"
#include "timer.h"
#include "logic.h"
int main(void)
{
	require(led_init(), "LED init");
	require(clock_run(), "Clock prerequisite");
	require(gpt_init(), "GPT init");
	require(uart_init(), "UART init");
	uart_text("UART1 115200-8N1 echo, q exits\r\n");
	for (;;) { char c; int rc = uart_try_get(&c); if (rc == NO_DATA) continue;
		require(rc, "UART read"); if (c == 'q' || c == 'Q') return 0; require(uart_put(c), "UART write"); }
}
