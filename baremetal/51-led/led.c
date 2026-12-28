#include <stdint.h>
#include "led.h"

#define REG32(addr)          (*(volatile uint32_t *)(addr))
#define CCM_CCGR(n)          REG32(0x020C4068U + 4U * (n))
#define SW_MUX_GPIO1_IO03    REG32(0x020E0068U)
#define SW_PAD_GPIO1_IO03    REG32(0x020E02F4U)
#define GPIO1_GDIR           REG32(0x0209C004U)
#define GPIO1_DR             REG32(0x0209C000U)
#define LED_GPIO_BIT         (1U << 3)

extern void data_sync_barrier(void);

static void clk_enable(void)
{
    for (unsigned int i = 0; i < 7; ++i)
        CCM_CCGR(i) = UINT32_MAX;

    /* 调用 start.s 中的屏障，等待时钟寄存器写入完成。 */
    data_sync_barrier();
}

void led_init(void)
{
    clk_enable();
    SW_MUX_GPIO1_IO03 = 5U;
    SW_PAD_GPIO1_IO03 = 0x10B0U;

    /* 沿用 01-led-s 的整字写入，其余 GPIO1 引脚设为输入。 */
    GPIO1_GDIR = LED_GPIO_BIT;
}

void led_on(void)
{
    /* GPIO1_IO03 低电平点亮，同时清零整个 GPIO1 数据寄存器。 */
    GPIO1_DR = 0U;
}
