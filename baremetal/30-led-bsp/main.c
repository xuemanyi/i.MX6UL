#include "board.h"
int main(void)
{
	led_init();
	for (;;) { led_set(true); rough_delay(400); led_set(false); rough_delay(400); }
}
