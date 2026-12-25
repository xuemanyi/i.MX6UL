#include "board.h"
#include "gpio.h"
#include "clock.h"
#include "soc.h"
#include "mmio.h"
#include "uart.h"
static bool buzzer_ready;
static void (*cleanup_fn)(void);
void error_cleanup(void (*cleanup)(void)) { cleanup_fn = cleanup; }
int led_init(void)
{
	clock_gate(1, 13, true);
	gpio_output(GPIO1, 3, true);
	pin_mux(0x020e0068, 0x020e02f4, 5, 0x10b0);
	return OK;
}
int led_set(bool on) { return gpio_write(GPIO1, 3, !on); }
int beep_init(void)
{
	clock_gate(1, 15, true);
	gpio_output(GPIO5, 1, true);
	pin_mux(0x0229000c, 0x02290050, 5, 0x10b0);
	buzzer_ready = true;
	return OK;
}
int beep_set(bool on) { return buzzer_ready ? gpio_write(GPIO5, 1, !on) : INVALID; }
int key_init(void)
{
	clock_gate(1, 13, true);
	gpio_input(GPIO1, 18);
	pin_mux(0x020e008c, 0x020e0318, 5, 0xf080);
	return OK;
}
bool key_pressed(void)
{
	bool high = true;
	gpio_read(GPIO1, 18, &high);
	return !high;
}
void rough_delay(uint32_t units)
{
	while (units--) for (volatile unsigned n = 0; n < 12000; ++n) { }
}
_Noreturn void halt_error(const char *message)
{
	(void)irq_save();
	if (cleanup_fn) cleanup_fn();
	(void)beep_set(false);
	(void)led_set(true);
	/* UART尚不可用时其发送接口立即报错，不强制初始化其他外设。 */
	uart_text("ERROR: "); uart_text(message); uart_text("\r\n");
	for (;;) {
#ifndef LAB_TEST
		__asm__ volatile ("wfi");
#endif
	}
}
