#include "gpio.h"
#include "mmio.h"
#include "soc.h"
static bool valid(uintptr_t p, unsigned pin)
{
	return (p == GPIO1 || p == GPIO3 || p == GPIO5) && pin < 32;
}
int gpio_write(uintptr_t port, unsigned pin, bool high)
{
	if (!valid(port, pin)) return INVALID;
	uint32_t saved = irq_save();
	modify32(port, BIT(pin), high ? BIT(pin) : 0);
	irq_restore(saved);
	return OK;
}
int gpio_output(uintptr_t port, unsigned pin, bool high)
{
	if (!valid(port, pin)) return INVALID;
	uint32_t saved = irq_save();
	/* 先置初值再切换方向，避免蜂鸣器/LED出现错误脉冲。 */
	modify32(port, BIT(pin), high ? BIT(pin) : 0);
	modify32(port + 4, BIT(pin), BIT(pin));
	irq_restore(saved);
	return OK;
}
int gpio_input(uintptr_t port, unsigned pin)
{
	if (!valid(port, pin)) return INVALID;
	uint32_t saved = irq_save();
	modify32(port + 4, BIT(pin), 0);
	irq_restore(saved);
	return OK;
}
int gpio_read(uintptr_t port, unsigned pin, bool *high)
{
	if (!valid(port, pin) || !high) return INVALID;
	*high = (rd32(port + 8) & BIT(pin)) != 0;
	return OK;
}
void key_irq_mask(bool masked) { modify32(GPIO1 + 0x14, BIT(18), masked ? 0 : BIT(18)); }
void key_irq_ack(void) { wr32(GPIO1 + 0x18, BIT(18)); }
void key_irq_config(void)
{
	key_irq_mask(true);
	modify32(GPIO1 + 0x1c, BIT(18), BIT(18));
	key_irq_ack();
}
