#include "board.h"
#include "uart.h"

int main(void)
{
    /* 该变量记录下一次翻转的起点，板级初始化会独立点亮硬件 LED。 */
    bool state = false;

    board_init();
    /* 复位超时时串口不可用，熄灯停机，避免继续等待无效的收发状态。 */
    if (uart_init() != 0) {
        led_set(false);
        for (;;) {
        }
    }

    for (;;) {
        uart_puts("Please input one character:");
        /* 一轮只消费一个字节。CR 和 LF 各自触发一次回显，没有行缓冲。 */
        uint8_t byte = uart_getc();

        /* 同一个字节先紧跟提示原样返回，再随下一行的标签输出一次。 */
        uart_putc(byte);
        uart_puts("\r\nYou input:");
        uart_putc(byte);
        uart_puts("\r\n\r\n");

        /* 保留原例状态序列：初始亮，首字节后仍亮，第二字节后灭。 */
        state = !state;
        led_set(state);
    }
}
