.syntax unified
.cpu cortex-a7
.arm
.section .vectors,"ax"
.global _start
_start:
	cpsid if
	/* 汇编实验不使用栈与C运行环境，入口仅限ROM/DCD。 */
	ldr r0, =0x020c406c
	ldr r1, [r0]
	orr r1, r1, #(3 << 26)
	str r1, [r0]
	ldr r0, =0x020c4070
	ldr r1, [r0]
	orr r1, r1, #(3 << 14)
	str r1, [r0]
	ldr r0, =0x0209c000
	ldr r1, [r0]
	orr r1, r1, #8
	str r1, [r0]
	ldr r1, [r0, #4]
	orr r1, r1, #8
	str r1, [r0, #4]
	ldr r2, =0x020e02f4
	ldr r3, =0x10b0
	str r3, [r2]
	ldr r2, =0x020e0068
	mov r3, #5
	str r3, [r2]
.Lblink:
	ldr r1, [r0]
	eor r1, r1, #8
	str r1, [r0]
	ldr r2, =2000000
.Ldelay:
	subs r2, r2, #1
	bne .Ldelay
	b .Lblink
.section .note.GNU-stack,"",%progbits
