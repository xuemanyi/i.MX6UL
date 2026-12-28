#include <assert.h>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>
#include "lcd.h"
#include "printf.h"

#define BASE 0x02000000U
#define REG(a) regs[((a) - BASE) / 4]
#define CTRL 0x021c8000U
#define LIGHT (REG(0x0209c000) & BIT(8))
#define GUARD 0xdeadbeefU

static uint32_t regs[0x1c8100 / 4];
static uint32_t pixels[1366 * 768 + 2];
static uint32_t *const fb = pixels + 1;
static char log_line[96];
static enum { NORMAL, TIMER_STOP, NO_LOCK, NO_RESET } fault;

int uart_printf(const char *fmt, ...)
{
	va_list args;
	int len;

	va_start(args, fmt);
	len = vsnprintf(log_line, sizeof(log_line), fmt, args);
	va_end(args);
	return len;
}

/* 在下一次访问前处理上一次 SET/CLR 写入，只模拟驱动轮询依赖的硬件反馈。 */
volatile uint32_t *mock_reg(uint32_t addr)
{
	assert(addr >= BASE && addr - BASE < sizeof(regs) && !(addr & 3));
	REG(CTRL) &= ~REG(CTRL + 8);
	REG(CTRL) |= REG(CTRL + 4);
	if ((REG(CTRL + 4) & BIT(31)) && fault != NO_RESET)
		REG(CTRL) |= BIT(30);
	REG(CTRL + 4) = REG(CTRL + 8) = 0;

	if (addr == 0x02098000)
		REG(addr) &= ~BIT(15);
	if (addr == 0x02098024 && fault != TIMER_STOP)
		REG(addr)++;
	if (addr == 0x020c80a0 && REG(addr) && fault != NO_LOCK)
		REG(addr) |= BIT(31);
	return &REG(addr);
}

static void setup(unsigned int code)
{
	memset(regs, 0, sizeof(regs));
	REG(0x0209c000) = BIT(8);
	REG(0x020a4008) = ((code & 1) << 28) | ((code & 2) << 19) |
			  ((code & 4) << 10);
	REG(CTRL) = BIT(31) | BIT(30);
	log_line[0] = 0;
	fault = NORMAL;
}

/* 由 15-lcd 的原始点阵按列独立计算，覆盖前景、背景、字序和坐标。 */
static uint32_t line_hash(unsigned int width, unsigned int y,
			  unsigned int height, unsigned int columns)
{
	uint32_t hash = 2166136261U;
	unsigned int col, row;

	for (col = 10; col < 10 + columns; col++)
		for (row = y; row < y + height; row++)
			hash = (hash ^ fb[row * width + col]) * 16777619U;
	return hash;
}

static const struct expected {
	unsigned int code, id, w, h, htotal, vtotal, left, top, hs, vs;
	unsigned int loop, pre, div;
} modes[] = {
	{0, 0x4342, 480, 272, 526, 289, 41, 9, 1, 1, 27, 8, 8},
	{1, 0x7084, 800, 480, 1057, 526, 47, 24, 1, 1, 30, 3, 7},
	{2, 0x7016, 1024, 600, 1344, 635, 160, 23, 20, 3, 32, 3, 5},
	{4, 0x4384, 800, 480, 976, 528, 136, 35, 48, 3, 42, 4, 8},
	{5, 0x1018, 1280, 800, 1440, 823, 90, 13, 10, 3, 35, 3, 5},
	{7, 0xff00, 1366, 768, 1792, 798, 356, 27, 143, 3, 32, 3, 3},
};

static void check_mode(const struct expected *e)
{
	unsigned int size = e->w * e->h;
	const struct panel *p;
	unsigned int i;

	setup(e->code);
	pixels[0] = fb[size] = GUARD;
	p = lcd_init(fb);
	assert(p && p->id == e->id && p->width == e->w && p->height == e->h);
	assert(LIGHT && REG(CTRL) == 0xa0f21);
	assert((REG(0x020c80a0) & 0x7f) == e->loop);
	assert(((REG(0x020c4038) >> 9) & 511) == (128 | ((e->pre - 1) << 3)));
	assert(((REG(0x020c4018) >> 23) & 7) == e->div - 1);
	assert(REG(CTRL + 0x30) == ((e->h << 16) | e->w));
	assert(REG(CTRL + 0x40) == (uint32_t)(uintptr_t)fb);
	assert(REG(CTRL + 0x50) == REG(CTRL + 0x40));
	assert(REG(CTRL + 0x70) == ((e->code == 7 ? 0x12300000 : 0x11300000) | e->vs));
	assert(REG(CTRL + 0x80) == e->vtotal);
	assert(REG(CTRL + 0x90) == ((e->hs << 18) | e->htotal));
	assert(REG(CTRL + 0xa0) == ((e->left << 16) | e->top));
	assert(REG(CTRL + 0xb0) == (BIT(18) | e->w));
	for (i = 0; i < size; i++)
		assert(fb[i] == 0xffffff);
	lcd_clear(p, fb, 0xff);
	lcd_demo_text(p, fb);
	assert(line_hash(e->w, 40, 32, 176) == 0x89e6e030);
	assert(line_hash(e->w, 80, 24, 132) == 0x38c8a10d);
	assert(line_hash(e->w, 110, 16, 104) == 0x3ac805db);
	assert(line_hash(e->w, 130, 12, 54) == 0x971f734d);
	assert(fb[0] == 0xff && fb[size - 1] == 0xff);
	assert(pixels[0] == GUARD && fb[size] == GUARD);
}

static void check_error(unsigned int code, int error, const char *message)
{
	setup(code);
	fault = error;
	assert(!lcd_init(fb));
	assert(!LIGHT && strstr(log_line, message));
}

int main(void)
{
	unsigned int i;

	for (i = 0; i < sizeof(modes) / sizeof(modes[0]); i++)
		check_mode(&modes[i]);
	check_error(3, NORMAL, "unknown panel code 3");
	check_error(6, NORMAL, "unknown panel code 6");
	check_error(0, TIMER_STOP, "GPT1 timeout");
	check_error(0, NO_LOCK, "PLL5 lock timeout");
	check_error(0, NO_RESET, "reset timeout");

	setup(0);
	REG(0x02098024) = UINT32_MAX - 10;
	assert(lcd_delay_ms(1000) && REG(0x02098024) == 32758);
	assert(!lcd_delay_ms(1001));
	puts("PASS: 6 LCD modes, framebuffer, text, faults and timer wrap");
	return 0;
}
