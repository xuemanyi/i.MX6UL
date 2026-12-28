#include <stdint.h>

#define CCM_CCGR0         0x020C4068U
#define CCM_CCGR_COUNT    7U
#define SW_MUX_GPIO1_IO03 0x020E0068U
#define SW_PAD_GPIO1_IO03 0x020E02F4U
#define GPIO1_GDIR        0x0209C004U
#define GPIO1_DR          0x0209C000U
#define LED_GPIO_BIT      (1U << 3)

/* 栈尚未建立，裸函数只使用无操作数的基本汇编。 */
__attribute__((naked, noreturn, section(".text._start")))
void _start(void)
{
    __asm__ volatile(
        "cps #0x13\n\t"
        "ldr sp, =0x80200000\n\t"
        "b main");
}

static inline void write32(uintptr_t addr, uint32_t value)
{
    __asm__ volatile("str %0, [%1]"
                     :
                     : "r" (value), "r" (addr)
                     : "memory");
}

static inline void clk_enable(void)
{
    uintptr_t addr = CCM_CCGR0;
    unsigned int count = CCM_CCGR_COUNT;

    /* 地址和计数在循环中改写，不能与后续迭代仍需使用的值共用寄存器。 */
    __asm__ volatile(
        "1: str %[value], [%[addr]], #4\n\t"
        "subs %[count], %[count], #1\n\t"
        "bne 1b\n\t"
        "dsb sy"
        : [addr] "+&r" (addr), [count] "+&r" (count)
        : [value] "r" (UINT32_MAX)
        : "cc", "memory");
}

static inline void led_init(void)
{
    clk_enable();
    write32(SW_MUX_GPIO1_IO03, 5U);
    write32(SW_PAD_GPIO1_IO03, 0x10B0U);
    /* 沿用 01-led-s 的整字写入，仅 GPIO1_IO03 为输出。 */
    write32(GPIO1_GDIR, LED_GPIO_BIT);
}

static inline void led_on(void)
{
    /* LED 低电平有效，整字写入也会清零其余输出锁存位。 */
    write32(GPIO1_DR, 0U);
}

int main(void)
{
    led_init();
    led_on();
    __asm__ volatile("1: b 1b");
    __builtin_unreachable();
}
