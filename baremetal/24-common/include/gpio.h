#ifndef LAB_GPIO_H
#define LAB_GPIO_H
#include "base.h"
int gpio_output(uintptr_t port, unsigned pin, bool high);
int gpio_input(uintptr_t port, unsigned pin);
int gpio_write(uintptr_t port, unsigned pin, bool high);
int gpio_read(uintptr_t port, unsigned pin, bool *high);
/* 配置双边沿；驱动仅处理 GPIO1_IO18，主循环负责重新使能。 */
void key_irq_mask(bool masked);
void key_irq_ack(void);
void key_irq_config(void);
#endif
