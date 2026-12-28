#include <stddef.h>
#include "lcd.h"
#include "mmio.h"
#include "printf.h"

#define CCGR1		REG32(0x020c406cU)
#define CCGR2		REG32(0x020c4070U)
#define CCGR3		REG32(0x020c4074U)
#define CBCMR		REG32(0x020c4018U)
#define CSCDR2		REG32(0x020c4038U)
#define PLL_VIDEO	REG32(0x020c80a0U)
#define PLL_NUM		REG32(0x020c80b0U)
#define PLL_DENOM	REG32(0x020c80c0U)
#define MISC2		REG32(0x020c8170U)
#define PIX_GATE	(3U << 10)

#define GPT_CR		REG32(0x02098000U)
#define GPT_PR		REG32(0x02098004U)
#define GPT_CNT		REG32(0x02098024U)
#define GPIO1_DR	REG32(0x0209c000U)
#define GPIO1_GDIR	REG32(0x0209c004U)
#define GPIO3_DR	REG32(0x020a4000U)
#define GPIO3_GDIR	REG32(0x020a4004U)
#define GPIO3_PSR	REG32(0x020a4008U)
#define BACKLIGHT	BIT(8)
#define MUX(offset)	REG32(0x020e0000U + (offset))
#define PAD(offset)	REG32(0x020e028cU + (offset))
#define DATA_PIN(n)	(0x118U + 4U * (n))

#define LCDIF(offset)	REG32(0x021c8000U + (offset))
#define CTRL		LCDIF(0x00)
#define CTRL_SET	LCDIF(0x04)
#define CTRL_CLR	LCDIF(0x08)
#define CTRL1		LCDIF(0x10)
#define TRANSFER_COUNT	LCDIF(0x30)
#define CUR_BUF		LCDIF(0x40)
#define NEXT_BUF	LCDIF(0x50)
#define VDCTRL(n)	LCDIF(0x70 + 0x10 * (n))
#define SFTRST		BIT(31)
#define CLKGATE		BIT(30)
#define POLL_LIMIT	1000000U

/* 下标为 M2:M1:M0。两款 800x480 屏的消隐区和像素时钟不同。 */
static const struct panel panels[8] = {
	/*     ID     宽    高   VS  VB  VF   HS   HB   HF  PLL PRE DIV  VGA */
	[0] = {0x4342,  480, 272, 1,  8,  8,   1,  40,   5, 27, 8, 8, false},
	[1] = {0x7084,  800, 480, 1, 23, 22,   1,  46, 210, 30, 3, 7, false},
	[2] = {0x7016, 1024, 600, 3, 20, 12,  20, 140, 160, 32, 3, 5, false},
	[4] = {0x4384,  800, 480, 3, 32, 13,  48,  88,  40, 42, 4, 8, false},
	[5] = {0x1018, 1280, 800, 3, 10, 10,  10,  80,  70, 35, 3, 5, false},
	[7] = {0xff00, 1366, 768, 3, 24,  3, 143, 213,  70, 32, 3, 3, true},
};

static bool timer_init(void)
{
	unsigned int retries = POLL_LIMIT;

	GPT_CR = 0;
	GPT_CR = BIT(15);
	while (GPT_CR & BIT(15)) {
		if (!--retries)
			return false;
	}
	/* 沿用 53 的 CKIL 自由计数方案，无需重配 ARM 和 IPG 时钟。 */
	GPT_PR = 0;
	GPT_CR = BIT(9) | (4U << 6) | BIT(0);
	return true;
}

bool lcd_delay_ms(unsigned int ms)
{
	uint32_t start, last, now, ticks;
	unsigned int retries = POLL_LIMIT;

	if (ms > 1000)
		return false;

	ticks = (ms * 32768U + 999U) / 1000U;
	start = GPT_CNT;
	last = start;
	/* 无符号减法处理计数回绕，只有连续读到相同值才消耗停表预算。 */
	do {
		now = GPT_CNT;
		if (now != last) {
			last = now;
			retries = POLL_LIMIT;
		} else if (!--retries) {
			return false;
		}
	} while (now - start < ticks);

	return true;
}

static void prepare_pins(void)
{
	unsigned int n;

	/* 背光高有效。先压低，避免识别或时钟初始化失败时亮白屏。 */
	GPIO1_DR &= ~BACKLIGHT;
	GPIO1_GDIR |= BACKLIGHT;
	MUX(0x7c) = 5;
	PAD(0x7c) = 0xb9;

	/* VSYNC 临时输出高电平打开板上模拟开关，三个颜色最高位作输入。 */
	GPIO3_GDIR &= ~(BIT(12) | BIT(20) | BIT(28));
	GPIO3_DR |= BIT(3);
	GPIO3_GDIR |= BIT(3);
	MUX(0x110) = 5;
	PAD(0x110) = 0x10b0;
	for (n = 7; n < 24; n += 8) {
		MUX(DATA_PIN(n)) = 5;
		PAD(DATA_PIN(n)) = 0xf080;
	}
}

static void rgb_pins(void)
{
	unsigned int offset;

	/* CLK、ENABLE、HSYNC、VSYNC 连续排列。跳过 0x114 的 LCD_RESET。 */
	for (offset = 0x104; offset <= 0x110; offset += 4) {
		MUX(offset) = 0;
		PAD(offset) = 0xb9;
	}
	REG32(0x020e05dcU) = 0; /* HSYNC 输入选择 */
	for (offset = DATA_PIN(0); offset <= DATA_PIN(23); offset += 4) {
		MUX(offset) = 0;
		PAD(offset) = 0xb9;
	}
}

static bool pixel_clock(const struct panel *p)
{
	unsigned int retries = POLL_LIMIT;

	/* 24 MHz × loop / pre / div。分数项用 0/1，保留 MISC2 其他时钟字段。 */
	CCGR3 &= ~PIX_GATE;
	PLL_NUM = 0;
	PLL_DENOM = 1;
	PLL_VIDEO = (2U << 19) | p->loop;
	while (!(PLL_VIDEO & BIT(31))) {
		if (!--retries)
			return false;
	}
	PLL_VIDEO |= BIT(13);
	MISC2 &= ~(3U << 30);
	/* LCDIF_PRE_SEL=2 选 PLL5，LCDIF_SEL=0 选两级分频后的时钟。 */
	CSCDR2 = (CSCDR2 & ~(0x1ffU << 9)) | (2U << 15) |
		 ((p->pre - 1U) << 12);
	CBCMR = (CBCMR & ~(7U << 23)) | ((p->div - 1U) << 23);
	CCGR3 |= PIX_GATE;
	io_sync();
	return true;
}

static bool wait_ctrl(uint32_t mask, uint32_t expected)
{
	unsigned int retries = POLL_LIMIT;

	while ((CTRL & mask) != expected) {
		if (!--retries)
			return false;
	}
	return true;
}

static bool reset_controller(void)
{
	/* 先退出旧复位状态，再请求复位，硬件拉高 CLKGATE 表示已响应。 */
	CTRL_CLR = SFTRST;
	if (!wait_ctrl(SFTRST, 0))
		return false;
	CTRL_CLR = CLKGATE;
	CTRL_SET = SFTRST;
	if (!wait_ctrl(CLKGATE, CLKGATE))
		return false;
	CTRL_CLR = SFTRST;
	if (!wait_ctrl(SFTRST, 0))
		return false;
	CTRL_CLR = CLKGATE;
	return wait_ctrl(CLKGATE, 0);
}

static void start_scan(const struct panel *p, volatile uint32_t *fb)
{
	uint32_t hstart = p->hsync + p->hback;
	uint32_t vstart = p->vsync + p->vback;

	/* DOTCLK 连续扫描，主模式从 DDR 读 32 位像素，输出低 24 位。 */
	CTRL = BIT(19) | BIT(17) | (3U << 10) | (3U << 8) | BIT(5);
	CTRL1 = 7U << 16;
	TRANSFER_COUNT = ((uint32_t)p->height << 16) | p->width;
	VDCTRL(0) = BIT(28) | BIT(21) | BIT(20) | p->vsync |
		    (p->vga ? BIT(25) : BIT(24));
	VDCTRL(1) = vstart + p->height + p->vfront;
	VDCTRL(2) = ((uint32_t)p->hsync << 18) |
		    (hstart + p->width + p->hfront);
	VDCTRL(3) = (hstart << 16) | vstart;
	VDCTRL(4) = BIT(18) | p->width;

	/* 首帧与后续帧共用显存。启动 DMA 前先确保白色底图已写入 DDR。 */
	CUR_BUF = (uint32_t)(uintptr_t)fb;
	NEXT_BUF = (uint32_t)(uintptr_t)fb;
	io_sync();
	CTRL_SET = BIT(0);
}

const struct panel *lcd_init(volatile uint32_t *fb)
{
	const struct panel *p;
	uint32_t pins, code;

	CCGR1 |= (3U << 20) | (3U << 22); /* GPT1 总线和计数时钟 */
	CCGR2 |= (3U << 26) | (3U << 28); /* GPIO3 和 LCDIF 总线 */
	CCGR3 |= BIT(28); /* AXI，供 LCDIF 从 DDR 读取像素 */
	io_sync();
	prepare_pins();
	if (!timer_init() || !lcd_delay_ms(1)) {
		uart_printf("LCD: GPT1 timeout\r\n");
		return NULL;
	}

	/* 只采样一次 PSR，按 R7、G7、B7 分别拼入 bit0、bit1、bit2。 */
	pins = GPIO3_PSR;
	code = (pins >> 28) & 1U;
	code |= ((pins >> 20) & 1U) << 1;
	code |= ((pins >> 12) & 1U) << 2;
	p = &panels[code];
	if (!p->id) {
		uart_printf("LCD: unknown panel code %u\r\n", code);
		return NULL;
	}
	uart_printf("LCD ID=0x%x %ux%u\r\n", (unsigned int)p->id,
		    (unsigned int)p->width, (unsigned int)p->height);

	rgb_pins();
	if (!pixel_clock(p)) {
		uart_printf("LCD: PLL5 lock timeout\r\n");
		return NULL;
	}
	if (!reset_controller()) {
		uart_printf("LCD: reset timeout\r\n");
		return NULL;
	}

	lcd_clear(p, fb, 0x00ffffff);
	start_scan(p, fb);
	if (!lcd_delay_ms(10)) {
		CTRL_CLR = BIT(0);
		uart_printf("LCD: GPT1 stalled\r\n");
		return NULL;
	}
	GPIO1_DR |= BACKLIGHT;
	return p;
}
