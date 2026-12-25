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
	require(rtc_init(), "RTC init");
	const struct date start = {2026, 12, 25, 0, 0, 0}; require(rtc_set(&start), "RTC set");
	while (!quit_requested()) {
		struct date d; char output[96]; require(rtc_read(&d), "RTC snapshot");
		require(format(output, sizeof(output), "%u-%u-%u %u:%u:%u", d.year,d.month,d.day,d.hour,d.minute,d.second), "Date format");
		show_row(&screen, 2, output); require(sleep_ms(1000), "Delay");
	}
	lcd_stop(); return 0;
}
