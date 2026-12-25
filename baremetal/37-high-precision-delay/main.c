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
	bool on = false;
	while (!quit_requested()) { on = !on; led_set(on); require(sleep_us(1000), "GPT delay"); }
	led_set(false); return 0;
}
