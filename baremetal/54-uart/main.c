#include "board.h"
#include "uart.h"

int main(void)
{
    bool state = false;

    board_init();
    if (uart_init() != 0) {
        led_set(false);
        for (;;) {
        }
    }

    for (;;) {
        uart_puts("Please input one character:");
        uint8_t byte = uart_getc();

        uart_putc(byte);
        uart_puts("\r\nYou input:");
        uart_putc(byte);
        uart_puts("\r\n\r\n");

        /* 保留原例状态序列：初始亮，首字节后仍亮，第二字节后灭。 */
        state = !state;
        led_set(state);
    }
}
