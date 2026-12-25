#ifndef LAB_TIMER_H
#define LAB_TIMER_H
#include "base.h"
int gpt_init(void);
uint32_t time_us(void);
/* us < 2^31；失败时不保证已经等待指定时长。仅主循环调用。 */
int sleep_us(uint32_t us);
int sleep_ms(uint32_t ms);
int poll32(uintptr_t address, uint32_t mask, uint32_t expected, uint32_t us);
int early_poll(uintptr_t address, uint32_t mask, uint32_t expected);
/* EPIT 使用 1 MHz；初始化不启动，不改 GIC。 */
int epit_config(uint32_t us, bool periodic);
void epit_start(void);
void epit_stop(void);
void epit_ack(void);
#endif
