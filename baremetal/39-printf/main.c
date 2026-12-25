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
	char line[96], output[128];
	for (;;) {
		require(uart_text("Enter two integers, or q:\r\n"), "UART output");
		int rc = uart_line(line, sizeof(line));
		if (rc == OVERFLOW) { uart_text("ERROR: line too long\r\n"); continue; }
		require(rc, "UART line"); if (line[0] == 'q' && !line[1]) return 0;
		int32_t a, b, sum;
		if (parse_pair(line, &a, &b) || sum_checked(a, b, &sum)) { uart_text("ERROR: invalid input or overflow\r\n"); continue; }
		require(format(output, sizeof(output), "%d + %d = %d\r\n", (int)a, (int)b, (int)sum), "Format");
		require(uart_text(output), "UART output");
	}
}
