#include "board.h"
#include "clock.h"
#include "mmio.h"
#include "soc.h"
struct gpio_registers { volatile uint32_t data, direction, pad_status; };
_Static_assert(offsetof(struct gpio_registers, direction) == 4, "GPIO direction offset");
_Static_assert(offsetof(struct gpio_registers, pad_status) == 8, "GPIO pad offset");
_Static_assert(sizeof(struct gpio_registers) == 12, "GPIO layout");
int main(void)
{
	struct gpio_registers *gpio = (struct gpio_registers *)(uintptr_t)GPIO1;
	clock_gate(1, 13, true);
	gpio->data |= BIT(3); gpio->direction |= BIT(3);
	pin_mux(0x020e0068, 0x020e02f4, 5, 0x10b0);
	for (;;) { gpio->data ^= BIT(3); rough_delay(400); }
}
