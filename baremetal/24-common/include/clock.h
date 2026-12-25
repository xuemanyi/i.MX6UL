#ifndef LAB_CLOCK_H
#define LAB_CLOCK_H
#include "base.h"
/* 调用方保持 IRQ 关闭；不改变 DDR 所用 PLL2/PFD，前提不符返回 DEVICE。 */
int clock_run(void);
int clock_gate(unsigned bank, unsigned field, bool on);
void pin_mux(uintptr_t mux, uintptr_t pad, unsigned mode, uint32_t electrical);
#endif
