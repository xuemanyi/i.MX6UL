#include "clock.h"
#include "gpio.h"
#include "soc.h"
#include "board.h"
int main(void)
{
	clock_gate(1, 13, true); gpio_output(GPIO1, 3, true);
	pin_mux(0x020e0068, 0x020e02f4, 5, 0x10b0);
	for (;;) { gpio_write(GPIO1, 3, false); rough_delay(400);
		gpio_write(GPIO1, 3, true); rough_delay(400); }
}
