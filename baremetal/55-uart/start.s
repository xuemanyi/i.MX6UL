    .syntax unified
    .arm
    .section .text._start, "ax", %progbits
    .global _start
    .type _start, %function
_start:
    /* 轮询收发不需要中断，切到 SVC 模式后使用前级已初始化的 DDR。 */
    cpsid if, #0x13
    ldr sp, =0x80200000
    b main
    .size _start, . - _start
    .section .note.GNU-stack, "", %progbits
