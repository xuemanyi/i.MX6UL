#include "demo.h"
#include "clock.h"
#include "timer.h"
#include "logic.h"
#include "devices.h"
#include "bus.h"
#include "soc.h"
static void stop_display(void) { lcd_stop(); }
static void stop_devices(void) { i2c_stop(I2C1); lcd_stop(); }
int main(void)
{
	require(led_init(), "LED init");
	require(clock_run(), "Clock prerequisite");
	require(gpt_init(), "GPT init");
	require(uart_init(), "UART init");
	struct surface screen; require(lcd_init(&screen), "LCD init"); error_cleanup(stop_display);
	require(i2c_init(I2C1), "I2C1 init"); error_cleanup(stop_devices); int rc = light_init();
	if (rc) { i2c_stop(I2C1); lcd_stop(); halt_error("AP3216C init"); }
	while (!quit_requested()) {
		struct light_sample v; char output[96]; rc = light_read(&v);
		if (rc) { i2c_stop(I2C1); lcd_stop(); halt_error("AP3216C read"); }
		require(format(output, sizeof(output), "IR=%u ALS=%u PS=%u", (unsigned)v.ir,(unsigned)v.als,(unsigned)v.proximity), "Light format");
		show_row(&screen, 2, output); require(sleep_ms(200), "Delay");
	}
	i2c_stop(I2C1); lcd_stop(); return 0;
}
