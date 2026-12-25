#include "devices.h"
#include "clock.h"
#include "timer.h"
#include "irq.h"
#include "gpio.h"
#include "mmio.h"
#include "soc.h"
static volatile uint32_t sample;
static bool active;
static void refill(void *arg)
{
	(void)arg;
	unsigned occupied = rd32(PWM1 + 4) & 7u;
	for (unsigned n = occupied; n < 4; ++n) wr32(PWM1 + 12, sample);
	wr32(PWM1 + 4, BIT(3));
}
int pwm_init(void)
{
	active = false; sample = 0;
	clock_gate(4, 8, true);
	wr32(PWM1, BIT(3));
	int rc = poll32(PWM1, BIT(3), 0, 10000);
	if (rc) return rc;
	/* IPG=66MHz/66，周期1000tick，FIFO由IRQ独占写入。 */
	wr32(PWM1, BIT(26) | BIT(16) | (65u << 4));
	wr32(PWM1 + 8, 0); wr32(PWM1 + 16, 998); refill(NULL);
	if ((rc = gic_attach(IRQ_PWM, refill, NULL))) return rc;
	if ((rc = gic_enable(IRQ_PWM, true))) { gic_detach(IRQ_PWM); return rc; }
	pin_mux(0x020e007c, 0x020e0308, 0, 0xb090);
	wr32(PWM1 + 8, 1); modify32(PWM1, 1, 1);
	active = true;
	return OK;
}
int pwm_set(unsigned percent)
{
	if (!active || percent > 100) return INVALID;
	uint32_t flags = irq_save(); sample = percent * 10; irq_restore(flags);
	return OK;
}
void pwm_stop(void)
{
	uint32_t flags = irq_save();
	wr32(PWM1 + 8, 0); modify32(PWM1, 1, 0);
	if (active) gic_detach(IRQ_PWM);
	active = false;
	gpio_output(GPIO1, 8, false); pin_mux(0x020e007c, 0x020e0308, 5, 0xb090);
	irq_restore(flags);
}
