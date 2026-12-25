#include "demo.h"
#include "clock.h"
#include "timer.h"
#include "logic.h"
#include "devices.h"
#include "bus.h"
#include "soc.h"
#include "irq.h"
static void stop_display(void) { lcd_stop(); }
static void stop_devices(void) { pwm_stop(); lcd_stop(); }
int main(void)
{
	require(led_init(), "LED init");
	require(clock_run(), "Clock prerequisite");
	require(gpt_init(), "GPT init");
	require(uart_init(), "UART init");
	struct surface screen; require(lcd_init(&screen), "LCD init"); error_cleanup(stop_display);
	require(gic_init(), "GIC init"); int rc = pwm_init();
	if (rc) { pwm_stop(); lcd_stop(); halt_error("PWM init"); }
	error_cleanup(stop_devices); cpu_irq_enable(); unsigned level = 0; int direction = 1;
	while (!quit_requested()) {
		char output[80]; require(pwm_set(level), "PWM duty");
		require(format(output, sizeof(output), "BACKLIGHT %u%%", level), "PWM format"); show_row(&screen, 2, output);
		require(sleep_ms(30), "Delay"); if (level == 100) direction = -1; if (level == 0) direction = 1;
		level = (unsigned)((int)level + direction);
	}
	pwm_stop(); lcd_stop(); return 0;
}
