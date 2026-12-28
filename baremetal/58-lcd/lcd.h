#ifndef LCD_H
#define LCD_H

#include <stdbool.h>
#include <stdint.h>

/**
 * struct panel - 根据 M2:M1:M0 选择的只读面板参数
 * @id: 板端串口报告的十六进制型号
 * @width: 每行有效像素数
 * @height: 每帧有效行数
 * @vsync: 垂直同步脉宽，单位为行
 * @vback: 垂直后肩行数
 * @vfront: 垂直前肩行数
 * @hsync: 水平同步脉宽，单位为像素时钟
 * @hback: 水平后肩，单位为像素时钟
 * @hfront: 水平前肩，单位为像素时钟
 * @loop: PLL5 的整数倍频数
 * @pre: LCDIF 第一级分频数，取值 1 到 8
 * @div: LCDIF 第二级分频数，取值 1 到 8
 * @vga: VGA 使用与 RGB 屏相反的 DOTCLK 和 DE 极性
 */
struct panel {
	uint16_t id, width, height;
	uint16_t vsync, vback, vfront;
	uint16_t hsync, hback, hfront;
	uint8_t loop, pre, div;
	bool vga;
};

/**
 * lcd_init() - 识别面板、配置视频时钟并启动单缓冲扫描
 * @fb: 物理地址与 CPU 地址一致的连续显存，最大帧占 0x400800 字节
 *
 * Context: board_init() 和 UART 初始化完成后调用一次，独占 GPT1 和 PLL5。
 * Return: 成功返回静态只读参数，失败时保持背光关闭并返回 NULL。
 */
const struct panel *lcd_init(volatile uint32_t *fb);

/**
 * lcd_delay_ms() - 以 GPT1 的 32768 Hz 时钟轮询延时
 * @ms: 需要等待的毫秒数，最大 1000
 *
 * Return: 计时完成返回 true，计数停止或参数超出范围返回 false。
 */
bool lcd_delay_ms(unsigned int ms);

/**
 * lcd_clear() - 将一帧写成纯色
 * @panel: lcd_init() 成功返回的面板参数
 * @fb: 与该面板绑定的显存首地址
 * @color: 低 24 位为 RGB 的像素值
 */
void lcd_clear(const struct panel *panel, volatile uint32_t *fb, uint32_t color);

/**
 * lcd_demo_text() - 在单帧中绘制四行白底红字
 * @panel: lcd_init() 成功返回的面板参数
 * @fb: 至少容纳 width 乘 height 个 32 位像素的显存
 */
void lcd_demo_text(const struct panel *panel, volatile uint32_t *fb);

#endif
