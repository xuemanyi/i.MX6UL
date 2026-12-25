#ifndef LAB_BOARD_H
#define LAB_BOARD_H
#include "base.h"
int led_init(void);
int led_set(bool on);
int beep_init(void);
int beep_set(bool on);
int key_init(void);
bool key_pressed(void);
void rough_delay(uint32_t units);
/* 演示可登记已成功初始化资源的清理函数；IRQ关闭后、错误输出前调用。 */
void error_cleanup(void (*cleanup)(void));
/* 演示错误终止：关闭 IRQ、关闭蜂鸣器，LED 常亮；不属于驱动错误处理。 */
_Noreturn void halt_error(const char *message);
#endif
