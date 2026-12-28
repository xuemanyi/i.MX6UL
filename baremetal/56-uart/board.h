#ifndef BOARD_H
#define BOARD_H

#include <stdbool.h>

/* 在 uart_init 前调用一次。配置共享时钟和复用，点亮 LED 并关闭蜂鸣器。 */
void board_init(void);
/* 参数表达可见状态，低电平有效的极性由板级实现处理。 */
void led_set(bool on);

#endif
