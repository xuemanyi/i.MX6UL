#include <stddef.h>
#include "lcd.h"
#include "font.h"

void lcd_clear(const struct panel *panel, volatile uint32_t *fb, uint32_t color)
{
	unsigned int pixels = (unsigned int)panel->width * panel->height;
	unsigned int i;

	for (i = 0; i < pixels; ++i)
		fb[i] = color;
}

static const uint8_t *glyph(unsigned char ch, unsigned int size)
{
	if (ch < ' ' || ch > '~')
		return NULL;

	switch (size) {
	case 12:
		return asc2_1206[ch - ' '];
	case 16:
		return asc2_1608[ch - ' '];
	case 24:
		return asc2_2412[ch - ' '];
	case 32:
		return asc2_3216[ch - ' '];
	default:
		return NULL;
	}
}

/*
 * 每列占 ceil(size / 8) 字节。12 点阵最后一个字节只取高四位，
 * 余下填充位不能当作下一列的起始像素。坐标超界时裁掉不可见部分。
 */
static void draw_line(const struct panel *panel, volatile uint32_t *fb,
		      unsigned int y, unsigned int size, const char *text)
{
	unsigned int x = 10;
	unsigned int stride = (size + 7) / 8;
	unsigned int col, row;

	while (*text && x < panel->width) {
		const uint8_t *bits = glyph(*text++, size);

		if (!bits)
			return;
		for (col = 0; col < size / 2 && x < panel->width; ++col, ++x) {
			for (row = 0; row < size && y + row < panel->height; ++row) {
				unsigned int pos = (y + row) * panel->width + x;
				uint8_t mask = 0x80U >> (row % 8);

				fb[pos] = bits[col * stride + row / 8] & mask ?
					  0x00ff0000U : 0x00ffffffU;
			}
		}
	}
}

void lcd_demo_text(const struct panel *panel, volatile uint32_t *fb)
{
	draw_line(panel, fb, 40, 32, "ALPHA IMX6U");
	draw_line(panel, fb, 80, 24, "RGBLCD TEST");
	draw_line(panel, fb, 110, 16, "ATOM@ALIENTEK");
	draw_line(panel, fb, 130, 12, "2019/8/14");
}
