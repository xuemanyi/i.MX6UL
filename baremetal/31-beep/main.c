#include "board.h"
int main(void)
{
	led_init(); beep_init();
	for (;;) { beep_set(true); led_set(true); rough_delay(100);
		beep_set(false); led_set(false); rough_delay(900); }
}
