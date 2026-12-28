#include "mmio.h"
#include "uart.h"

/* 下列偏移以字节为单位。数据端口按 32 位访问，字符只占低 8 位。 */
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

/* UCR 控制收发器，UFCR 设置参考分频，USR2 提供硬件更新的轮询标志。 */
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
    /* 禁用串口后整字写入 UCR2，复位期间不沿用前级的收发和帧格式配置。 */
    UCR1 = 0;
    UCR2 = 0;
    while (!(UCR2 & UCR2_SRST)) {
        if (--retries == 0)
            return -1;
    }

    /* 8 位数据、无校验、1 位停止位，忽略 RTS，使用 UART RX 输入。 */
    UCR2 = UCR2_SRST | UCR2_RXEN | UCR2_TXEN | UCR2_WS | UCR2_IRTS;
    /* 板级输入选择器配置好后，还需接通控制器内部的 RX 输入路径。 */
    UCR3 |= UCR3_RXDMUXSEL;

    /* 参考时钟不分频，24000000 × (47 + 1) / (16 × (624 + 1)) = 115200。 */
    /* RFDIV 的编码 5 表示除以 1。UBIR 和 UBMR 存放的是分子、分母各减一。 */
    UFCR = UFCR_DIV1;
    UBIR = 47;
    UBMR = 624;
    /* 所有配置就绪后再使能 UART，未打开串口中断。 */
    UCR1 = UCR1_UARTEN;
    return 0;
}

uint8_t uart_getc(void)
{
    /* 只轮询状态寄存器。读取 URXD 会取走一个接收项，不能用它反复探测。 */
    while (!(USR2 & USR2_RDR)) {
    }
    /* 截取数据位。此接口不向调用者报告高位中的帧错误或奇偶校验错误。 */
    return (uint8_t)URXD;
}

void uart_putc(uint8_t byte)
{
    /* 等待上一字节发送完成再写下一字节。逐字节等待会限制吞吐量。 */
    while (!(USR2 & USR2_TXDC)) {
    }
    UTXD = byte;
}

void uart_puts(const char *str)
{
    /* 换行由调用方显式提供，含零字节的数据需按长度调用 uart_putc。 */
    while (*str)
        uart_putc((uint8_t)*str++);
}
