#include "mmio.h"
#include "uart.h"

#define UART1_BASE      0x02020000U
#define URXD            REG32(UART1_BASE + 0x00U)
#define UTXD            REG32(UART1_BASE + 0x40U)
#define UCR1            REG32(UART1_BASE + 0x80U)
#define UCR2            REG32(UART1_BASE + 0x84U)
#define UCR3            REG32(UART1_BASE + 0x88U)
#define UFCR            REG32(UART1_BASE + 0x90U)
#define USR2            REG32(UART1_BASE + 0x98U)
#define UBIR            REG32(UART1_BASE + 0xa4U)
#define UBMR            REG32(UART1_BASE + 0xa8U)

#define UCR1_UARTEN     BIT(0)
#define UCR2_SRST       BIT(0)
#define UCR2_RXEN       BIT(1)
#define UCR2_TXEN       BIT(2)
#define UCR2_WS         BIT(5)
#define UCR2_IRTS       BIT(14)
#define UCR3_RXDMUXSEL  BIT(2)
#define UFCR_DIV1       (5U << 7)
#define USR2_RDR        BIT(0)
#define USR2_TXDC       BIT(3)

int uart_init(void)
{
    unsigned int retries = 100000U;

    /* 清 SRST 发起复位，硬件完成后置位。用轮询次数限制等待。 */
    UCR1 = 0;
    UCR2 = 0;
    while (!(UCR2 & UCR2_SRST)) {
        if (--retries == 0)
            return -1;
    }

    /* 8 位数据、无校验、1 位停止位，忽略 RTS，使用 UART RX 输入。 */
    UCR2 = UCR2_SRST | UCR2_RXEN | UCR2_TXEN | UCR2_WS | UCR2_IRTS;
    UCR3 |= UCR3_RXDMUXSEL;

    /* 参考时钟不分频，24000000 × (47 + 1) / (16 × (624 + 1)) = 115200。 */
    UFCR = UFCR_DIV1;
    UBIR = 47;
    UBMR = 624;
    UCR1 = UCR1_UARTEN;
    return 0;
}

uint8_t uart_getc(void)
{
    while (!(USR2 & USR2_RDR)) {
    }
    return (uint8_t)URXD;
}

void uart_putc(uint8_t byte)
{
    while (!(USR2 & USR2_TXDC)) {
    }
    UTXD = byte;
}

void uart_puts(const char *str)
{
    while (*str)
        uart_putc((uint8_t)*str++);
}
