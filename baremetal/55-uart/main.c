#include "board.h"
#include "uart.h"

#define LINE_CAPACITY 256U

int main(void)
{
    uint8_t line[LINE_CAPACITY];
    unsigned int length = 0;
    bool skip_lf = false;
    bool overflow = false;
    bool led_on = true;

    board_init();
    if (uart_init() != 0) {
        led_set(false);
        for (;;) {
        }
    }

    uart_puts("Please input a line:");
    for (;;) {
        uint8_t byte = uart_getc();

        /* CR 立即提交，若紧接着收到 LF，则它仍属于上一个行结束符。 */
        if (skip_lf && byte == '\n') {
            skip_lf = false;
            continue;
        }
        skip_lf = (byte == '\r');

        if (byte != '\r' && byte != '\n') {
            /* 超长后一直丢弃到行尾，避免把被截断的输入当作完整行。 */
            if (overflow)
                continue;
            if (byte == '\b' || byte == 0x7f) {
                if (length)
                    --length;
            } else if (length < sizeof(line)) {
                line[length++] = byte;
            } else {
                overflow = true;
            }
            continue;
        }

        if (overflow) {
            uart_puts("\r\nLine too long.");
        } else {
            uart_puts("\r\nYou input:");
            /* 按长度回显，行内的 NUL 也能原样发送。 */
            for (unsigned int i = 0; i < length; ++i)
                uart_putc(line[i]);
            led_on = !led_on;
            led_set(led_on);
        }

        length = 0;
        overflow = false;
        uart_puts("\r\n\r\nPlease input a line:");
    }
}
