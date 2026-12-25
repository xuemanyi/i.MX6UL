#include "demo.h"
#include "clock.h"
#include "timer.h"
#include "logic.h"
#include "devices.h"
#include "bus.h"
#include "soc.h"
static void stop_display(void) { lcd_stop(); }
static void stop_devices(void) { i2c_stop(I2C2); lcd_stop(); }
int main(void)
{
	require(led_init(), "LED init");
	require(clock_run(), "Clock prerequisite");
	require(gpt_init(), "GPT init");
	require(uart_init(), "UART init");
	struct surface screen; require(lcd_init(&screen), "LCD init"); error_cleanup(stop_display);
	require(i2c_init(I2C2), "I2C2 init"); error_cleanup(stop_devices); struct touch touch;
	int rc = touch_init(&touch, screen.width, screen.height);
	if (rc) { i2c_stop(I2C2); lcd_stop(); halt_error("Touch init"); }
	while (!quit_requested()) {
		struct contacts points; rc = touch_read(&touch, &points);
		if (rc < 0) { i2c_stop(I2C2); lcd_stop(); halt_error("Touch frame"); }
		if (!rc) {
			for (unsigned i = 0; i < points.count; ++i) {
				char output[80]; require(format(output, sizeof(output), "ID%u X=%u Y=%u", (unsigned)points.id[i],(unsigned)points.x[i],(unsigned)points.y[i]), "Touch format");
				show_row(&screen, i + 2, output); rectangle(&screen, points.x[i], points.y[i], 4, 4, 0xff0000);
			}
			barrier();
		}
		require(sleep_ms(20), "Delay");
	}
	i2c_stop(I2C2); lcd_stop(); return 0;
}
