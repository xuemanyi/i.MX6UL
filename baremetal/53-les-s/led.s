    .syntax unified
    .arm
    .text
    .global _start
    .type _start, %function

    .equ CCM_CCGR0,     0x020c4068
    .equ MUX_IO03,      0x020e0068
    .equ PAD_IO03,      0x020e02f4
    .equ GPIO1_DR,      0x0209c000
    .equ GPIO_GDIR,     4
    .equ LED_BIT,       (1 << 3)

    .equ GPT1,          0x02098000
    .equ GPT_CR,        0
    .equ GPT_PR,        4
    .equ GPT_CNT,       0x24
    .equ GPT_SWR,       (1 << 15)
    .equ GPT_CKIL,      (4 << 6)
    .equ GPT_FREE_RUN,  (1 << 9)
    .equ GPT_ENABLE,    1

    .equ FRAME_TICKS,   128            /* 32768 Hz / 128 = 256 Hz */
    .equ HALF_FRAMES,   64             /* 64 帧为 250 ms */
    .equ DUTY_STEP,     FRAME_TICKS / HALF_FRAMES

_start:
    /* 沿用 01-led-s 的 CCGR0 至 CCGR6 时钟配置。 */
    ldr r0, =CCM_CCGR0
    mvn r1, #0
    mov r2, #7
1:
    str r1, [r0], #4
    subs r2, r2, #1
    bne 1b
    dsb sy

    ldr r0, =MUX_IO03
    mov r1, #5
    str r1, [r0]
    ldr r0, =PAD_IO03
    ldr r1, =0x10b0
    str r1, [r0]

    /* 低电平有效。先预置灭灯电平，再使能输出，保留其他引脚。 */
    ldr r4, =GPIO1_DR
    ldr r5, [r4]
    bic r5, r5, #LED_BIT             /* r5 点亮，r6 熄灭 */
    orr r6, r5, #LED_BIT
    str r6, [r4]
    ldr r0, [r4, #GPIO_GDIR]
    orr r0, r0, #LED_BIT
    str r0, [r4, #GPIO_GDIR]

    /* GPT1 选用 32768 Hz 低频时钟，不依赖前级设置的 IPG 频率。 */
    ldr r7, =GPT1
    mov r0, #0
    str r0, [r7, #GPT_CR]
    mov r0, #GPT_SWR
    str r0, [r7, #GPT_CR]
reset_wait:
    ldr r0, [r7, #GPT_CR]
    tst r0, #GPT_SWR
    bne reset_wait
    mov r0, #0
    str r0, [r7, #GPT_PR]
    ldr r0, =(GPT_CKIL | GPT_FREE_RUN | GPT_ENABLE)
    str r0, [r7, #GPT_CR]

    ldr r8, =FRAME_TICKS
    mov r9, #0                       /* 本帧低电平持续计数 */
    mov r10, #DUTY_STEP
    ldr r11, [r7, #GPT_CNT]          /* 帧起点，按固定周期递增 */

pwm_frame:
    /* 0% 跳过点亮，100% 跳过熄灭，避免端点产生窄脉冲。 */
    cmp r9, #0
    beq led_off
    str r5, [r4]
    cmp r9, r8
    beq wait_end
wait_on:
    ldr r0, [r7, #GPT_CNT]
    sub r0, r0, r11
    cmp r0, r9
    blo wait_on
led_off:
    str r6, [r4]
wait_end:
    /* 无符号差值允许 CNT 在一帧内回绕。 */
    ldr r0, [r7, #GPT_CNT]
    sub r0, r0, r11
    cmp r0, r8
    blo wait_end
    add r11, r11, r8

    /* 每帧改变 2 个计数，在 0% 和 100% 处反向。 */
    add r9, r9, r10
    cmp r9, #0
    cmpne r9, r8
    rsbeq r10, r10, #0
    b pwm_frame
    .size _start, . - _start
