#if STARTUP_STAGE != 4 && STARTUP_STAGE != 5 && STARTUP_STAGE != 9
#error Invalid STARTUP_STAGE
#endif

.global _start

_start:
#if STARTUP_STAGE == 9
	/* 09～20 新增异常向量表，复位时先屏蔽 IRQ，再配置 CP15 和 IRQ/SYS 栈。 */
	ldr pc, =Reset_Handler
	ldr pc, =Undefined_Handler
	ldr pc, =SVC_Handler
	ldr pc, =PrefAbort_Handler
	ldr pc, =DataAbort_Handler
	ldr pc, =NotUsed_Handler
	ldr pc, =IRQ_Handler
	ldr pc, =FIQ_Handler

/*
 * Reset entry.
 *
 * Disable IRQ, disable MMU/cache/branch prediction, initialize stack
 * pointers for IRQ/SYS/SVC modes, then jump to C entry.
 */
Reset_Handler:
	cpsid i

	/*
	 * Disable I-cache, D-cache, alignment check, branch prediction
	 * and MMU before entering C code.
	 */
	mrc p15, 0, r0, c1, c0, 0
	bic r0, r0, #(1 << 12)
	bic r0, r0, #(1 << 2)
	bic r0, r0, #0x2
	bic r0, r0, #(1 << 11)
	bic r0, r0, #0x1
	mcr p15, 0, r0, c1, c0, 0

	/*
	 * Set IRQ mode stack.
	 */
	mrs r0, cpsr
	bic r0, r0, #0x1f
	orr r0, r0, #0x12
	msr cpsr, r0
	ldr sp, =0x80600000

	/*
	 * Set SYS mode stack.
	 */
	mrs r0, cpsr
	bic r0, r0, #0x1f
	orr r0, r0, #0x1f
	msr cpsr, r0
	ldr sp, =0x80400000

#endif
	/* 04 引入，所有实验进入 main 前均使用 SVC 栈。 */
	mrs r0, cpsr
	bic r0, r0, #0x1f
	orr r0, r0, #0x13
	msr cpsr, r0
	ldr sp, =0x80200000

#if STARTUP_STAGE == 9
	/* 09～20 沿用原先的开中断时机，不执行早期实验的 BSS 清零循环。 */
	cpsie i
#else
	/* 04～08 按链接脚本提供的边界清零 BSS。 */
	ldr	r0, =__bss_start
	ldr	r1, =__bss_end
	mov	r2, #0

clear_bss:
	cmp	r0, r1
	strlo	r2, [r0], #4
	blo	clear_bss

#endif
	b main

#if STARTUP_STAGE == 9
/* 09 起由 bsp/int 提供 system_irqhandler，早期实验不链接该模块。 */
Undefined_Handler:
	ldr r0, =Undefined_Handler
	bx r0

SVC_Handler:
	ldr r0, =SVC_Handler
	bx r0

PrefAbort_Handler:
	ldr r0, =PrefAbort_Handler
	bx r0

DataAbort_Handler:
	ldr r0, =DataAbort_Handler
	bx r0

NotUsed_Handler:
	ldr r0, =NotUsed_Handler
	bx r0

/*
 * IRQ exception handler.
 *
 * Save IRQ context, read interrupt ID from GICC_IAR, switch to SVC mode
 * to run the C-level IRQ dispatcher, then write GICC_EOIR and restore
 * the interrupted context.
 */
IRQ_Handler:
	push {lr}
	push {r0-r3, r12}

	mrs r0, spsr
	push {r0}

	/*
	 * Read private peripheral base address from CP15 and locate
	 * the GIC CPU interface.
	 */
	mrc p15, 4, r1, c15, c0, 0
	add r1, r1, #0x2000

	/*
	 * Read GICC_IAR.
	 *
	 * r0 contains the interrupt acknowledge value and will be passed
	 * as the first argument to system_irqhandler().
	 */
	ldr r0, [r1, #0x0c]
	push {r0, r1}

	/*
	 * Run the C IRQ dispatcher in SVC mode.
	 */
	cps #0x13
	push {lr}

	ldr r2, =system_irqhandler
	blx r2

	pop {lr}

	/*
	 * Return to IRQ mode and signal end of interrupt.
	 */
	cps #0x12
	pop {r0, r1}
	str r0, [r1, #0x10]

	pop {r0}
	msr spsr_cxsf, r0

	pop {r0-r3, r12}
	pop {lr}

	/*
	 * Return from IRQ.
	 */
	subs pc, lr, #4

FIQ_Handler:
	ldr r0, =FIQ_Handler
	bx r0
#elif STARTUP_STAGE == 5
/* 05～08 新增非可执行栈标记，保留各阶段原有的 ELF 属性。 */
.section .note.GNU-stack,"",%progbits
#endif
