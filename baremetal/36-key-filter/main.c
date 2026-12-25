#include "demo.h"
#include "clock.h"
#include "timer.h"
#include "logic.h"
#include "irq.h"
#include "gpio.h"
#include "soc.h"
static volatile uint32_t edges, ticks;
static void edge(void *arg) { (void)arg; key_irq_mask(true); key_irq_ack(); ++edges; epit_start(); }
static void tick(void *arg) { (void)arg; epit_ack(); ++ticks; }
static void stop_sources(void) { key_irq_mask(true); epit_stop(); key_irq_ack(); gic_detach(IRQ_EPIT); gic_detach(IRQ_GPIO1_HIGH); }
int main(void)
{
	require(led_init(), "LED init");
	require(clock_run(), "Clock prerequisite");
	require(gpt_init(), "GPT init");
	require(uart_init(), "UART init");
	key_init(); require(gic_init(), "GIC init"); key_irq_config(); require(epit_config(5000, true), "EPIT init");
	require(gic_attach(IRQ_GPIO1_HIGH, edge, NULL), "GPIO attach"); require(gic_attach(IRQ_EPIT, tick, NULL), "EPIT attach");
	require(gic_enable(IRQ_EPIT, true), "EPIT enable"); require(gic_enable(IRQ_GPIO1_HIGH, true), "GPIO enable");
	key_irq_mask(false); error_cleanup(stop_sources); cpu_irq_enable();
	struct debounce d; bool tracking = false, on = false;
	while (!quit_requested()) {
		if (event_take(&edges)) { tracking = true; debounce_init(&d, false, time_us()); }
		if (event_take(&ticks) && tracking) {
			if (debounce_update(&d, key_pressed(), time_us()) == 1) { on = !on; led_set(on); }
			if (!d.candidate && (uint32_t)(time_us() - d.since) >= 20000) {
				uint32_t flags = irq_save(); epit_stop(); ticks = 0; tracking = false;
				key_irq_ack(); key_irq_mask(false); irq_restore(flags);
			}
		}
	}
	uint32_t flags = irq_save(); key_irq_mask(true); epit_stop(); key_irq_ack();
	gic_detach(IRQ_EPIT); gic_detach(IRQ_GPIO1_HIGH); irq_restore(flags); led_set(false); return 0;
}
