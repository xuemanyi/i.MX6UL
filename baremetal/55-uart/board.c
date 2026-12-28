#include "board.h"
#include "mmio.h"

#define CCM_CSCDR1      REG32(0x020c4024U)
#define CCM_CCGR1       REG32(0x020c406cU)
#define CCM_CCGR2       REG32(0x020c4070U)
#define CCM_CCGR5       REG32(0x020c407cU)
#define UART_CLK_OSC    BIT(6)
#define UART_CLK_PODF   0x3fU
#define UART1_GATE      (3U << 24)

#define TX_MUX          REG32(0x020e0084U)
#define RX_MUX          REG32(0x020e0088U)
#define RX_SELECT       REG32(0x020e0624U)
#define TX_PAD          REG32(0x020e0310U)
#define RX_PAD          REG32(0x020e0314U)
#define LED_MUX         REG32(0x020e0068U)
#define LED_PAD         REG32(0x020e02f4U)
/* UL 的 TAMPER1 属于主 IOMUXC，ULL 则使用独立的 SNVS 地址空间。 */
#ifdef IMX6UL
#define BEEP_MUX        REG32(0x020e0020U)
#define BEEP_PAD        REG32(0x020e02acU)
#else
#define BEEP_MUX        REG32(0x0229000cU)
#define BEEP_PAD        REG32(0x02290050U)
#endif
#define PAD_CONFIG      0x10b0U

#define GPIO1_DR        REG32(0x0209c000U)
#define GPIO1_GDIR      REG32(0x0209c004U)
#define GPIO5_DR        REG32(0x020ac000U)
#define GPIO5_GDIR      REG32(0x020ac004U)
#define LED             BIT(3)
#define BEEP            BIT(1)

void led_set(bool on)
{
    if (on)
        GPIO1_DR &= ~LED;
    else
        GPIO1_DR |= LED;
}

void board_init(void)
{
    /* UART 共用时钟源。关闭 UART1 门控后选 24 MHz 振荡器，分频系数为 1。 */
    CCM_CCGR5 &= ~UART1_GATE;
    CCM_CSCDR1 = (CCM_CSCDR1 & ~UART_CLK_PODF) | UART_CLK_OSC;
    CCM_CCGR5 |= UART1_GATE;
    CCM_CCGR1 |= (3U << 26) | (3U << 30); /* GPIO1、GPIO5 */
    CCM_CCGR2 |= 3U << 14;                /* IOMUXC */
#ifndef IMX6UL
    CCM_CCGR2 |= 3U << 4;                 /* IOMUXC_SNVS */
#endif
    __asm__ volatile("dsb sy" ::: "memory");

    /* ALT0 选择 UART1 DCE，接收通路还需选中 UART1_RX_DATA。 */
    TX_MUX = 0;
    RX_MUX = 0;
    RX_SELECT = 3;
    TX_PAD = PAD_CONFIG;
    RX_PAD = PAD_CONFIG;

    LED_MUX = 5;
    LED_PAD = PAD_CONFIG;
    led_set(true);
    GPIO1_GDIR |= LED;

    /* SNVS_TAMPER1 复用为 GPIO5_IO01，先预置高电平避免蜂鸣。 */
    BEEP_MUX = 5;
    BEEP_PAD = PAD_CONFIG;
    GPIO5_DR |= BEEP;
    GPIO5_GDIR |= BEEP;
}
