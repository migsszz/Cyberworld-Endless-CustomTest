/* lcd_canvas.h */
#include "lcd_canvas.h"

#include "colour_filter.h"
#include "lcd_frame.h"
#include "platform.h"

static unsigned was;
static unsigned gen;

/* whether the engine's colours are changed now (and the count stepped where
 * those they take did): on a screen of the app's own by the filter alone */
static bool on_now(void) {
	unsigned c = platform_own_screen() ? LCD_COLOURS(LCD_COLOUR_OFF, colour_filter_now()) : lcd_colours();
	if (c != was) {
		was = c;
		++gen;
	}
	return c != 0;
}

unsigned lcd_canvas_gen(void) {
	on_now();
	return gen;
}

uint32_t lcd_canvas_argb(uint32_t c) {
	if (!on_now()) return c;
	return platform_own_screen() ? colour_filter_argb(colour_filter_now(), c) : lcd_correct_argb(c);
}

SDL_Color lcd_canvas_colour(SDL_Color c) {
	uint32_t k = lcd_canvas_argb((uint32_t)c.r << 16 | (uint32_t)c.g << 8 | c.b);
	return (SDL_Color){ (Uint8)(k >> 16), (Uint8)(k >> 8), (Uint8)k, c.a };
}

void lcd_canvas_pixels(uint32_t *px, int n) {
	if (!on_now()) return;
	if (platform_own_screen()) colour_filter_pixels(colour_filter_now(), px, n);
	else lcd_correct_pixels(px, n);
}
