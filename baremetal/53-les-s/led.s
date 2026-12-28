/*
 * i.MX6UL 裸机心跳灯：用 GPT1 计时，软件控制 GPIO1_IO03 的低电平宽度。
 * 每帧先亮后灭，逐帧改变点亮时间，250 ms 渐亮、250 ms 渐暗。
 *
 * 前级应已初始化 DDR，屏蔽中断，并允许按物理地址访问外设。
 * 从 _start 进入后一直轮询，不使用栈，不返回。运行期间独占 GPT1。
 */
    .syntax unified
    .arm
    .text
    .global _start
    .type _start, %function

    /* 前四项是寄存器物理地址，GPIO_GDIR 是相对 GPIO1_DR 的字节偏移。 */
    .equ CCM_CCGR0,     0x020c4068
    .equ MUX_IO03,      0x020e0068
    .equ PAD_IO03,      0x020e02f4
    .equ GPIO1_DR,      0x0209c000
    .equ GPIO_GDIR,     4
    .equ LED_BIT,       (1 << 3)

    /* GPT1 基地址及控制、预分频、当前计数寄存器的字节偏移。 */
    .equ GPT1,          0x02098000
    .equ GPT_CR,        0
    .equ GPT_PR,        4
    .equ GPT_CNT,       0x24
    /* GPT_CR 位域：软件复位、时钟源选择、自由运行、计数使能。 */
    .equ GPT_SWR,       (1 << 15)
    .equ GPT_CKIL,      (4 << 6)
    .equ GPT_FREE_RUN,  (1 << 9)
    .equ GPT_ENABLE,    1

    /*
     * 一帧持续 128 / 32768 秒，约 3.906 ms。一个心跳包含两个半周期，
     * 共 2 × 64 × 128 = 16384 个计数，即 500 ms。
     * DUTY_STEP 用整数除法计算。调整参数时需保证 HALF_FRAMES 非零且
     * 能整除 FRAME_TICKS，否则步长可能为零或越过反向判断的端点。
     */
    .equ FRAME_TICKS,   128            /* 32768 Hz / 128 = 256 Hz */
    .equ HALF_FRAMES,   64             /* 64 帧为 250 ms */
    .equ DUTY_STEP,     FRAME_TICKS / HALF_FRAMES

_start:
    /*
     * 沿用 01-led-s 的全时钟门控配置。MVN 将 0 按位取反得到全 1。
     * 每次 STR 写入一个 CCGR 后将 r0 增加 4，SUBS 递减剩余个数并更新
     * 标志位。1b 指向前一个数字标签 1，直到七个寄存器全部写完。
     * DSB SY 等待前面的访问完成，再配置依赖这些时钟的外设。
     */
    ldr r0, =CCM_CCGR0
    mvn r1, #0
    mov r2, #7
1:
    str r1, [r0], #4
    subs r2, r2, #1
    bne 1b
    dsb sy

    /*
     * MUX_MODE = 5 将引脚交给 GPIO1 控制。PAD 沿用原实验的 0x10B0，
     * 使能保持器，SPEED = 2、DSE = 6，采用慢转换速率。
     */
    ldr r0, =MUX_IO03
    mov r1, #5
    str r1, [r0]
    ldr r0, =PAD_IO03
    ldr r1, =0x10b0
    str r1, [r0]

    /*
     * GPIO1_IO03 低电平点亮。BIC 清除 bit3，ORR 置位 bit3，分别得到
     * r5、r6 两个可直接写回 DR 的值。先写高电平，再置 GDIR 的 bit3
     * 切换为输出，避免启用输出时因原锁存值为低而短暂点亮。
     * 其余位取自初始化时的快照，若其他代码并发修改 DR，后续整字
     * 写入会覆盖这些修改。r4、r5、r6 在 PWM 循环中保持不变。
     */
    ldr r4, =GPIO1_DR
    ldr r5, [r4]
    bic r5, r5, #LED_BIT             /* r5 点亮，r6 熄灭 */
    orr r6, r5, #LED_BIT
    str r6, [r4]
    ldr r0, [r4, #GPIO_GDIR]
    orr r0, r0, #LED_BIT
    str r0, [r4, #GPIO_GDIR]

    /* r7 始终保存 GPT1 基地址。先停表并请求软件复位，清除前级配置。 */
    ldr r7, =GPT1
    mov r0, #0
    str r0, [r7, #GPT_CR]
    mov r0, #GPT_SWR
    str r0, [r7, #GPT_CR]
reset_wait:
    /* TST 只检查 SWR 位。硬件清零前持续等待，此处没有超时退出路径。 */
    ldr r0, [r7, #GPT_CR]
    tst r0, #GPT_SWR
    bne reset_wait
    /*
     * PR 清零，CLKSRC[8:6] 取 4，选择 32768 Hz 的 CKIL 时钟。
     * FRR 使计数器自由运行，计满 32 位后回绕。后续只读取 CNT，
     * 不按帧重启 GPT1，也不依赖比较中断。
     */
    mov r0, #0
    str r0, [r7, #GPT_PR]
    ldr r0, =(GPT_CKIL | GPT_FREE_RUN | GPT_ENABLE)
    str r0, [r7, #GPT_CR]

    /*
     * r8 是每帧总计数，r9 是其中点亮的计数，点亮占空比为 r9 / r8。
     * r10 是有符号步长，渐亮时为 +2，渐暗时为 -2。
     * r11 记录本帧计划起点，首次读取 CNT 的值无需为零。
     */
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
    /*
     * r0 = 当前计数 - 帧起点。BLO 按无符号数比较，经过的计数小于
     * r9 时继续保持低电平。例如 r9 = 64 时，前半帧亮、后半帧灭。
     */
    ldr r0, [r7, #GPT_CNT]
    sub r0, r0, r11
    cmp r0, r9
    blo wait_on
led_off:
    /* 全灭帧直接到这里，普通帧在点亮时间结束后到这里。 */
    str r6, [r4]
wait_end:
    /*
     * 仍以 r11 为基准等到整帧结束，点亮时间已包含在这 128 个计数内。
     * 32 位减法按模 2^32 计算，例如起点为 0xfffffff0、当前值为 0x10
     * 时差值仍为 32，因此跨过 CNT 回绕点也能判断本帧是否结束。
     */
    ldr r0, [r7, #GPT_CNT]
    sub r0, r0, r11
    cmp r0, r8
    blo wait_end
    /* 从计划起点推进一帧，避免把每次轮询和分支的延迟累加到周期中。 */
    add r11, r11, r8

    /*
     * 先计算下一帧的点亮时间，再决定后续步长是否反向。
     * 若 r9 为 0，CMPNE 跳过并保留 Z = 1；否则比较 r9 与 r8。
     * 任一端点都会使 Z = 1，RSBEQ 执行 r10 = 0 - r10。
     * 因此亮度序列为 0、2、…、126、128、126、…、2、0，每个端点
     * 只占一帧，下一帧便向相反方向变化。
     */
    add r9, r9, r10
    cmp r9, #0
    cmpne r9, r8
    rsbeq r10, r10, #0
    b pwm_frame
    .size _start, . - _start
