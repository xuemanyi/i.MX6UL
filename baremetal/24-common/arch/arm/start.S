.syntax unified
.cpu cortex-a7
.arm
.section .vectors,"ax"
.balign 32
.global _start
_start:
	b boot
	b cpu_stop
	b cpu_stop
	b cpu_stop
	b cpu_stop
	b cpu_stop
	b irq_entry
	b cpu_stop
.section .text.boot,"ax"
boot:
	cpsid if
	/* 入口只接受 ROM/DCD 路径；不尝试清理其他固件的脏缓存。 */
	mrs r0, cpsr
	and r0, r0, #0x1f
	cmp r0, #0x13
	bne cpu_stop
	mrc p15, 0, r0, c1, c0, 0
	tst r0, #4
	bne cpu_stop
	bic r0, r0, #1
	bic r0, r0, #(1 << 12)
	bic r0, r0, #(1 << 13)
	bic r0, r0, #(1 << 11)
	mcr p15, 0, r0, c1, c0, 0
	dsb sy
	isb
	cps #0x12
	ldr sp, =__irq_top
	cps #0x13
	ldr sp, =__svc_top
	ldr r0, =_start
	mcr p15, 0, r0, c12, c0, 0
	isb
	ldr r0, =__bss_begin
	ldr r1, =__bss_end
	mov r2, #0
.Lzero:
	cmp r0, r1
	strlo r2, [r0], #4
	blo .Lzero
	bl main
.global cpu_stop
cpu_stop:
	cpsid if
.Lstop:
	wfi
	b .Lstop
.weak irq_dispatch
irq_dispatch:
	b cpu_stop
.section .text.irq,"ax"
irq_entry:
	/* LR_irq 指向下一条之后；保存8个字保持AAPCS栈对齐。 */
	sub lr, lr, #4
	stmdb sp!, {r0-r3, r12, lr}
	mrs r0, spsr
	stmdb sp!, {r0, r1}
	bl irq_dispatch
	ldmia sp!, {r0, r1}
	msr spsr_cxsf, r0
	ldmia sp!, {r0-r3, r12, lr}
	movs pc, lr
.section .note.GNU-stack,"",%progbits
