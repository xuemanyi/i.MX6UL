#ifndef LAB_GRAPHICS_H
#define LAB_GRAPHICS_H
#include "base.h"
struct surface { uint32_t *pixels; unsigned width, height; size_t capacity; };
int surface_init(struct surface *s, uint32_t *pixels, unsigned w, unsigned h, size_t capacity);
void pixel(struct surface *s, int x, int y, uint32_t color);
void rectangle(struct surface *s, int x, int y, unsigned w, unsigned h, uint32_t color);
void line(struct surface *s, unsigned x1, unsigned y1, unsigned x2, unsigned y2, uint32_t color);
void text(struct surface *s, unsigned x, unsigned y, const char *value, uint32_t color);
struct panel {
	unsigned strap, width, height, hs, hb, hf, vs, vb, vf, pll, pre, div;
};
extern const struct panel alpha_panels[];
extern const size_t alpha_panel_count;
int lcd_init(struct surface *s);
void lcd_stop(void);
#endif
