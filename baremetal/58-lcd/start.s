    .syntax unified
    .arm
    /* 链接脚本按段名将入口固定在镜像首地址，CPU 以 ARM 指令集进入。 */
    .section .text._start, "ax", %progbits
    .global _start
    .type _start, %function
_start:
    /* 前级已初始化 DDR。轮询收发无需中断，也不需要为 IRQ 单独分配栈。 */
    /* 同时屏蔽 IRQ、FIQ 并切换到 SVC，随后设置该模式独立的栈指针。 */
    cpsid if, #0x13
    ldr sp, =0x80200000
    /* 栈顶按 8 字节对齐并向低地址增长。main 不返回，直接跳转即可。 */
    b main
    .size _start, . - _start
    .section .note.GNU-stack, "", %progbits
