#include "demo.h"
#include "clock.h"
#include "timer.h"
#include "logic.h"
#include "devices.h"
#include "bus.h"
#include "soc.h"
static void stop_display(void) { lcd_stop(); }
int main(void)
{
	require(led_init(), "LED init");
	require(clock_run(), "Clock prerequisite");
	require(gpt_init(), "GPT init");
	require(uart_init(), "UART init");
	struct surface screen; require(lcd_init(&screen), "LCD init"); error_cleanup(stop_display);
	static const uint32_t colors[] = {0xff0000,0x00ff00,0x0000ff,0xffffff}; unsigned n = 0;
	while (!quit_requested()) {
		rectangle(&screen, 0, 0, screen.width, screen.height, colors[n++ % 4]);
		rectangle(&screen, 10, 40, 120, 40, 0xffff00); line(&screen, 0, 0, screen.width-1, screen.height-1, 0);
		text(&screen, 12, 100, "IMX6ULL SELF DRAWN 3X5", 0); barrier(); require(sleep_ms(1000), "Delay");
	}
	lcd_stop(); return 0;
}
