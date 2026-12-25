#ifndef LAB_IRQ_H
#define LAB_IRQ_H
#include "base.h"
typedef void (*irq_callback)(void *context);
/* Secure SVC/Group0 入口；初始化和注册时全局 IRQ 必须关闭。 */
int gic_init(void);
int gic_attach(unsigned id, irq_callback fn, void *context);
int gic_enable(unsigned id, bool on);
int gic_detach(unsigned id);
void irq_dispatch(void);
void cpu_irq_enable(void);
/* 仅主循环使用，保存原 IRQ 状态后原子取走计数。 */
uint32_t event_take(volatile uint32_t *counter);
#endif
