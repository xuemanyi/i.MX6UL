#ifndef BOARD_H
#define BOARD_H

#include <stdbool.h>

/**
 * board_init() - 配置板级时钟、引脚和上电电平
 *
 * 在 uart_init() 前调用一次。共享 UART 时钟切换到 24 MHz，
 * 其他串口应保持空闲。初始化后 LED 亮，蜂鸣器关闭。
 */
void board_init(void);

/**
 * led_set() - 设置低电平有效的板载 LED
 * @on: true 点亮，false 熄灭
 *
 * 调用方须保证 GPIO1_DR 无并发写入。
 */
void led_set(bool on);

#endif
