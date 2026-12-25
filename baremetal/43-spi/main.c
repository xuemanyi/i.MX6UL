#include "demo.h"
#include "clock.h"
#include "timer.h"
#include "logic.h"
#include "devices.h"
#include "bus.h"
#include "soc.h"
static void stop_display(void) { lcd_stop(); }
static void stop_devices(void) { spi_stop(); lcd_stop(); }
int main(void)
{
	require(led_init(), "LED init");
	require(clock_run(), "Clock prerequisite");
	require(gpt_init(), "GPT init");
	require(uart_init(), "UART init");
	struct surface screen; require(lcd_init(&screen), "LCD init"); error_cleanup(stop_display);
	require(spi_init(), "ECSPI3 init"); error_cleanup(stop_devices); int rc = motion_init();
	if (rc) { spi_stop(); lcd_stop(); halt_error("ICM20608 init"); }
	show_row(&screen, 0, "SCALED X100: G, C, DPS");
	while (!quit_requested()) {
		struct motion_sample v; char output[96]; rc = motion_read(&v);
		if (rc) { spi_stop(); lcd_stop(); halt_error("ICM20608 read"); }
		for (unsigned axis = 0; axis < 7; ++axis) {
			require(format(output, sizeof(output), "CH%u RAW=%d X100=%d", axis,(int)v.raw[axis],(int)v.x100[axis]), "Motion format");
			show_row(&screen, axis + 2, output);
		}
		require(sleep_ms(200), "Delay");
	}
	spi_stop(); lcd_stop(); return 0;
}
