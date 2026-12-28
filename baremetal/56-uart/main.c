#include "board.h"
#include "uart.h"

/* 容量按字节计算。结束符不入缓冲区，也无需为字符串终止符预留空间。 */
#define LINE_CAPACITY 256U

int main(void)
{
    /* 仅 line[0..length) 有效。数组位于 SVC 栈上，整个接收循环复用它。 */
    uint8_t line[LINE_CAPACITY];
    unsigned int length = 0;
    bool skip_lf = false;
    bool overflow = false;
    /* 与 board_init 点亮 LED 后的状态一致，首次有效提交后熄灭。 */
    bool led_on = true;

    board_init();
    /* 软复位超时时无法依靠串口报告错误，熄灯后停机。 */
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

        /* 输入时只更新终端编辑区。完整回复和 LED 翻转留到行尾。 */
        if (byte != '\r' && byte != '\n') {
            /* 超长后一直丢弃到行尾，避免把被截断的输入当作完整行。 */
            if (overflow)
                continue;
            /* BS 和 DEL 每次删除一个字节。空行不递减，避免无符号长度下溢。 */
            if (byte == '\b' || byte == 0x7f) {
                if (length) {
                    --length;
                    /* 光标左移，空格覆盖旧字符，再左移到插入位置。 */
                    uart_puts("\b \b");
                }
            } else if (length < sizeof(line)) {
                line[length++] = byte;
                uart_putc(byte);
            } else {
                /* 第 257 个普通字节才触发溢出，恰好满行仍可退格或提交。 */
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
            /* 空行也算成功提交，超长行和 CRLF 中附带的 LF 不翻转 LED。 */
            led_on = !led_on;
            led_set(led_on);
        }

        /* 不必清空数组。保留 skip_lf，让下一轮识别跨两次读取的 CRLF。 */
        length = 0;
        overflow = false;
        uart_puts("\r\n\r\nPlease input a line:");
    }
}
