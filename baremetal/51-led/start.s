    .syntax unified
    .arm
    .section .text._start, "ax", %progbits
    .global _start
    .type _start, %function
_start:
    /* 进入 SVC 模式后设置该模式的栈，DDR 由前级初始化。 */
    cps #0x13
    ldr sp, =0x80200000
    b main
    .size _start, . - _start

    .text
    .global data_sync_barrier
    .type data_sync_barrier, %function
data_sync_barrier:
    dsb sy
    bx lr
    .size data_sync_barrier, . - data_sync_barrier

    .section .note.GNU-stack, "", %progbits
