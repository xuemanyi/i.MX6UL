#include "demo.h"
#include "clock.h"
#include "timer.h"
#include "logic.h"
#include "irq.h"
#include "gpio.h"
#include "soc.h"
static volatile uint32_t ticks;
static void tick(void *arg) { (void)arg; epit_ack(); ++ticks; }
static void stop_sources(void) { epit_stop(); gic_detach(IRQ_EPIT); }
int main(void)
{
	require(led_init(), "LED init");
	require(clock_run(), "Clock prerequisite");
	require(gpt_init(), "GPT init");
	require(uart_init(), "UART init");
	require(gic_init(), "GIC init"); require(epit_config(500000, true), "EPIT init");
	require(gic_attach(IRQ_EPIT, tick, NULL), "EPIT attach"); require(gic_enable(IRQ_EPIT, true), "EPIT enable");
	epit_start(); error_cleanup(stop_sources); cpu_irq_enable(); bool on = false;
	while (!quit_requested()) { if (event_take(&ticks) & 1) { on = !on; led_set(on); } }
	uint32_t flags = irq_save(); epit_stop(); gic_detach(IRQ_EPIT); irq_restore(flags);
	led_set(false); return 0;
}
