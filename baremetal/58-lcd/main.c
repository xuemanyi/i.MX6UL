#include "board.h"
#include "lcd.h"
#include "printf.h"
#include "uart.h"

#define FRAMEBUFFER ((volatile uint32_t *)0x89000000U)

static const uint32_t colors[] = {
	0x0000ff, 0x00ff00, 0xff0000, 0x00ffff, 0xffff00,
	0x8080ff, 0x000080, 0xffffff, 0x000000, 0xffa500,
};

int main(void)
{
	const struct panel *panel;
	unsigned int index = 0;
	bool state = false;

	board_init();
	if (uart_init())
		goto stop;

	uart_puts("LCD init\r\n");
	panel = lcd_init(FRAMEBUFFER);
	if (!panel)
		goto stop;

	for (;;) {
		lcd_clear(panel, FRAMEBUFFER, colors[index]);
		if (!lcd_delay_ms(1))
			break;
		lcd_demo_text(panel, FRAMEBUFFER);
		if (++index == sizeof(colors) / sizeof(colors[0]))
			index = 0;

		state = !state;
		led_set(state);
		if (!lcd_delay_ms(1000))
			break;
	}
	uart_puts("LCD: GPT1 stalled\r\n");
stop:
	led_set(false);
	for (;;)
		;
}
