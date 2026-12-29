/* What gfx.c shares with its text (gfx_text.c): the memory a screen is
 * drawn into with the colours it takes, and the textures let go where their
 * colours changed. */
#ifndef CW_GFX_RAW_H
#define CW_GFX_RAW_H

#include <SDL.h>
#include <stdbool.h>
#include <stdint.h>

#include "lcd_second.h"

/* gfx_draw_into's: RGBA8888 pixels, `stride` of them a row; px NULL, the
 * renderer draws. What is drawn is `mul` times as large about (mx, my)
 * (gfx_magnify), its colours the second screen's with `lcd` (gfx_memory_lcd) */
typedef struct { uint32_t *px; int w, h, stride, mul, mx, my; bool lcd; } GfxRaw;
extern GfxRaw gfx_raw;

/* an ARGB8888 colour as that memory takes it, its alpha kept */
static inline uint32_t gfx_raw_argb(uint32_t c) { return gfx_raw.lcd ? lcd_second_argb(c) : c; }
static inline SDL_Color gfx_raw_colour(SDL_Color c) {
	if (!gfx_raw.lcd) return c;
	uint32_t k = lcd_second_argb((uint32_t)c.r << 16 | (uint32_t)c.g << 8 | c.b);
	return (SDL_Color){ (Uint8)(k >> 16), (Uint8)(k >> 8), (Uint8)k, c.a };
}

/* where (x, y) falls as magnified */
static inline void gfx_raw_place(int *x, int *y) {
	*x = gfx_raw.mx + (*x - gfx_raw.mx) * gfx_raw.mul;
	*y = gfx_raw.my + (*y - gfx_raw.my) * gfx_raw.mul;
}

/* a fill's blend over one pixel: (r, g, b) already times a / 255 */
static inline uint32_t gfx_raw_blend(uint32_t d, unsigned r, unsigned g, unsigned b, unsigned a) {
	unsigned inva = 255 - a;
	return (inva * (d >> 24) / 255 + r) << 24 | (inva * (d >> 16 & 0xFF) / 255 + g) << 16
		| (inva * (d >> 8 & 0xFF) / 255 + b) << 8 | (inva * (d & 0xFF) / 255 + a);
}

/* The textures made from colours (sprites' frames, tiles, the font and its
 * lines) made again where the colours of lcd_canvas.h changed since:
 * Options' Colour correction or Colour filter, or a screen of its own */
void gfx_colours_follow(void);

/* The battle font read from the ROM, once; and its textures let go, the
 * atlas made again at once */
void gfx_text_init(void);
void gfx_text_forget(void);

#endif
