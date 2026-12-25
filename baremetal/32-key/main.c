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
	require(key_init(), "Key init");
	struct debounce d; debounce_init(&d, false, time_us());
	bool on = false;
	while (!quit_requested()) {
		if (debounce_update(&d, key_pressed(), time_us()) == 1) { on = !on; led_set(on); }
		require(sleep_ms(1), "Delay");
	}
	led_set(false); return 0;
}
