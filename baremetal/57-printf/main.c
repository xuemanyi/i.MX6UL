#include "board.h"
#include "input.h"
#include "printf.h"
#include "uart.h"

int main(void)
{
	bool skip_lf = false;
	bool state = false;

	board_init();
	if (uart_init() != 0) {
		/* 串口不可用时用 LED 熄灭指示启动失败。 */
		led_set(false);
		for (;;)
			;
	}

	for (;;) {
		enum input_status status;
		int a, b, sum;

		uart_printf("Input two integers separated by space:");
		status = read_pair(&skip_lf, &a, &b);
		if (status != INPUT_OK) {
			uart_printf("\r\n%s\r\n\r\n", status == INPUT_TOO_LONG ?
				    "Line too long." : "Invalid input.");
			continue;
		}

		if (__builtin_add_overflow(a, b, &sum)) {
			uart_printf("\r\nSum overflow.\r\n\r\n");
			continue;
		}
		uart_printf("\r\n%d + %d = %d\r\n\r\n", a, b, sum);

		/* 沿用原例，首次成功计算后仍亮，此后每次成功才翻转。 */
		state = !state;
		led_set(state);
	}
}
