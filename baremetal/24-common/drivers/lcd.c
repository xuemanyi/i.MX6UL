#include "graphics.h"
#include "clock.h"
#include "gpio.h"
#include "timer.h"
#include "mmio.h"
#include "soc.h"
void lcd_stop(void)
{
	gpio_write(GPIO1, 8, false);
	wr32(LCDIF + 8, 1);
	barrier();
}
int lcd_init(struct surface *s)
{
	if (!s) return INVALID;
	*s = (struct surface){0};
	clock_gate(2, 13, true); clock_gate(2, 14, true); clock_gate(3, 5, true); clock_gate(1, 13, true);
	gpio_output(GPIO1, 8, false); pin_mux(0x020e007c, 0x020e0308, 5, 0xb090);
	gpio_output(GPIO3, 3, true); pin_mux(0x020e0110, 0x020e039c, 5, 0x10b0);
	const unsigned pins[] = {12,20,28};
	const uintptr_t mux[] = {0x020e0134,0x020e0154,0x020e0174};
	for (unsigned i = 0; i < ARRAY_SIZE(pins); ++i) {
		gpio_input(GPIO3, pins[i]); pin_mux(mux[i], mux[i] + 0x28c, 5, 0xf080);
	}
	int rc = sleep_ms(1);
	if (rc) return rc;
	uint32_t level = rd32(GPIO3 + 8);
	unsigned strap = ((level >> 28) & 1) | ((level >> 19) & 2) | ((level >> 10) & 4);
	const struct panel *p = NULL;
	for (size_t i = 0; i < alpha_panel_count; ++i) if (alpha_panels[i].strap == strap) p = &alpha_panels[i];
	if (!p) return DEVICE;
	for (unsigned i = 0; i < 24; ++i) pin_mux(0x020e0118 + i * 4, 0x020e03a4 + i * 4, 0, 0xb9);
	for (unsigned i = 0; i < 4; ++i) pin_mux(0x020e0104 + i * 4, 0x020e0390 + i * 4, 0, 0xb9);
	wr32(0x020e05dc, 0);
	wr32(ANALOG + 0xb0, 0); wr32(ANALOG + 0xc0, 1);
	wr32(ANALOG + 0xa0, (2u << 19) | BIT(13) | p->pll);
	if ((rc = poll32(ANALOG + 0xa0, BIT(31), BIT(31), 100000))) return rc;
	modify32(ANALOG + 0x170, 3u << 30, 0);
	modify32(CCM + 0x38, (7u << 15)|(7u << 12)|(7u << 9), (2u << 15)|((p->pre-1) << 12));
	modify32(CCM + 0x18, 7u << 23, (p->div - 1) << 23);
	wr32(LCDIF + 8, BIT(31)|BIT(30)); wr32(LCDIF + 4, BIT(31));
	if ((rc = poll32(LCDIF, BIT(30), BIT(30), 10000))) return rc;
	wr32(LCDIF + 8, BIT(31)|BIT(30));
	if ((rc = poll32(LCDIF, BIT(31)|BIT(30), 0, 10000))) return rc;
	if ((rc = surface_init(s, (uint32_t *)(uintptr_t)FRAMEBUFFER, p->width, p->height, 1366u * 800))) return rc;
	rectangle(s, 0, 0, p->width, p->height, 0xffffff);
	wr32(LCDIF, BIT(19)|BIT(17)|(3u<<10)|(3u<<8)|BIT(5)); wr32(LCDIF + 0x10, 7u << 16);
	wr32(LCDIF + 0x30, (p->height << 16)|p->width);
	wr32(LCDIF + 0x70, BIT(28)|BIT(21)|BIT(20)|(strap == 7 ? BIT(25) : BIT(24))|p->vs);
	wr32(LCDIF + 0x80, p->height+p->vs+p->vb+p->vf);
	wr32(LCDIF + 0x90, (p->hs<<18)|(p->width+p->hs+p->hb+p->hf));
	wr32(LCDIF + 0xa0, ((p->hs+p->hb)<<16)|(p->vs+p->vb)); wr32(LCDIF + 0xb0, BIT(18)|p->width);
	wr32(LCDIF + 0x40, FRAMEBUFFER); wr32(LCDIF + 0x50, FRAMEBUFFER);
	barrier(); wr32(LCDIF + 4, 1); gpio_write(GPIO1, 8, true);
	return OK;
}
