#include "base.h"
#include "mmio.h"
#include "soc.h"
#include "board.h"
#ifndef LED_MODE
#define LED_MODE 0
#endif
#if LED_MODE < 0 || LED_MODE > 2
#error "LED_MODE must be 0 (fast), 1 (slow), or 2 (breathing)"
#endif
int main(void)
{
	/* 地址宏阶段直接访问本引脚，不使用板级LED封装。 */
	modify32(CCM + 0x6c, 3u << 26, 3u << 26);
	modify32(CCM + 0x70, 3u << 14, 3u << 14);
	modify32(GPIO1, BIT(3), BIT(3)); modify32(GPIO1 + 4, BIT(3), BIT(3));
	wr32(0x020e02f4, 0x10b0); wr32(0x020e0068, 5);
	for (;;) {
#if LED_MODE == 2
		for (unsigned step = 0; step < 200; ++step) {
			unsigned duty = step <= 100 ? step : 200 - step;
			for (unsigned hold = 0; hold < 10; ++hold)
				for (unsigned tick = 0; tick < 100; ++tick) {
					modify32(GPIO1, BIT(3), tick < duty ? 0 : BIT(3));
					for (volatile unsigned wait = 0; wait < 80; ++wait) { }
				}
		}
#else
		modify32(GPIO1, BIT(3), 0); rough_delay(LED_MODE ? 600 : 100);
		modify32(GPIO1, BIT(3), BIT(3)); rough_delay(LED_MODE ? 600 : 100);
#endif
	}
}
