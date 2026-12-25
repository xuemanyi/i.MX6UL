#include "graphics.h"
int surface_init(struct surface *s, uint32_t *pixels, unsigned w, unsigned h, size_t capacity)
{
	if (!s || !pixels || !w || !h || w > 4096 || h > 4096 || capacity / w < h) return INVALID;
	*s = (struct surface){pixels, w, h, capacity};
	return OK;
}
void pixel(struct surface *s, int x, int y, uint32_t color)
{
	if (s && s->pixels && x >= 0 && y >= 0 && (unsigned)x < s->width && (unsigned)y < s->height)
		s->pixels[(size_t)y * s->width + (unsigned)x] = color;
}
void rectangle(struct surface *s, int x, int y, unsigned w, unsigned h, uint32_t color)
{
	if (!s || !s->pixels) return;
	int64_t right = (int64_t)x + w, bottom = (int64_t)y + h;
	int left = x < 0 ? 0 : x, top = y < 0 ? 0 : y;
	if (right > s->width) right = s->width;
	if (bottom > s->height) bottom = s->height;
	for (int row = top; row < bottom; ++row)
		for (int col = left; col < right; ++col) pixel(s, col, row, color);
}
void line(struct surface *s, unsigned x1, unsigned y1, unsigned x2, unsigned y2, uint32_t color)
{
	/* 端点必须在画布内；拒绝超大坐标，避免无界Bresenham遍历。 */
	if (!s || x1 >= s->width || x2 >= s->width || y1 >= s->height || y2 >= s->height) return;
	int x = (int)x1, y = (int)y1, ex = (int)x2, ey = (int)y2;
	int dx = ex > x ? ex - x : x - ex, dy = ey > y ? y - ey : ey - y;
	int sx = x < ex ? 1 : -1, sy = y < ey ? 1 : -1, error = dx + dy;
	for (;;) {
		pixel(s, x, y, color);
		if (x == ex && y == ey) break;
		int twice = error * 2;
		if (twice >= dy) { error += dy; x += sx; }
		if (twice <= dx) { error += dx; y += sy; }
	}
}
/* 本组自绘3x5字模，按行存放，放大到6x10；未复制旧实验字库。 */
#define GLYPH(c,a,b,d,e,f) {c, a b d e f}
static const struct { char code; char bits[16]; } font[] = {
	GLYPH('0',"111","101","101","101","111"), GLYPH('1',"010","110","010","010","111"),
	GLYPH('2',"110","001","010","100","111"), GLYPH('3',"110","001","010","001","110"),
	GLYPH('4',"101","101","111","001","001"), GLYPH('5',"111","100","110","001","110"),
	GLYPH('6',"011","100","111","101","111"), GLYPH('7',"111","001","010","010","010"),
	GLYPH('8',"111","101","111","101","111"), GLYPH('9',"111","101","111","001","110"),
	GLYPH('A',"010","101","111","101","101"), GLYPH('B',"110","101","110","101","110"),
	GLYPH('C',"011","100","100","100","011"), GLYPH('D',"110","101","101","101","110"),
	GLYPH('E',"111","100","110","100","111"), GLYPH('F',"111","100","110","100","100"),
	GLYPH('G',"011","100","101","101","011"), GLYPH('H',"101","101","111","101","101"),
	GLYPH('I',"111","010","010","010","111"), GLYPH('J',"001","001","001","101","010"),
	GLYPH('K',"101","101","110","101","101"), GLYPH('L',"100","100","100","100","111"),
	GLYPH('M',"101","111","111","101","101"), GLYPH('N',"101","111","111","111","101"),
	GLYPH('O',"010","101","101","101","010"), GLYPH('P',"110","101","110","100","100"),
	GLYPH('Q',"010","101","101","111","011"), GLYPH('R',"110","101","110","101","101"),
	GLYPH('S',"011","100","010","001","110"), GLYPH('T',"111","010","010","010","010"),
	GLYPH('U',"101","101","101","101","111"), GLYPH('V',"101","101","101","101","010"),
	GLYPH('W',"101","101","111","111","101"), GLYPH('X',"101","101","010","101","101"),
	GLYPH('Y',"101","101","010","010","010"), GLYPH('Z',"111","001","010","100","111"),
	GLYPH('-',"000","000","111","000","000"), GLYPH(':',"000","010","000","010","000"),
	GLYPH('.',"000","000","000","000","010"), GLYPH('=',"000","111","000","111","000"),
	GLYPH('+',"000","010","111","010","000"), GLYPH('/',"001","001","010","100","100"),
	GLYPH('%',"101","001","010","100","101"), GLYPH(' ',"000","000","000","000","000")
};
void text(struct surface *s, unsigned x, unsigned y, const char *value, uint32_t color)
{
	if (!s || !value || x >= s->width || y >= s->height) return;
	while (*value && x < s->width) {
		char c = *value++;
		if (c >= 'a' && c <= 'z') c = (char)(c - 'a' + 'A');
		const char *pattern = NULL;
		for (unsigned i = 0; i < ARRAY_SIZE(font); ++i) if (font[i].code == c) pattern = font[i].bits;
		for (unsigned row = 0; row < 5; ++row)
			for (unsigned col = 0; col < 3; ++col)
				if (pattern && pattern[row * 3 + col] == '1') rectangle(s, (int)(x + col * 2), (int)(y + row * 2), 2, 2, color);
		x += 8;
	}
}
