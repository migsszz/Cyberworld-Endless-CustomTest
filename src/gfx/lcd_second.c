/* lcd_second.h */
#include "lcd_second.h"

#include "colour_filter.h"
#include "display.h"
#include "lcd_grid.h"

unsigned lcd_second_colours(void) { return display_second_filter() ? lcd_colours() : LCD_COLOURS(LCD_COLOUR_OFF, colour_filter_now()); }

uint32_t lcd_second_argb(uint32_t c) { return display_second_filter() ? lcd_correct_argb(c) : colour_filter_argb(colour_filter_now(), c); }

void lcd_second_pixels(uint32_t *px, int n) {
	if (display_second_filter()) lcd_correct_pixels(px, n);
	else colour_filter_pixels(colour_filter_now(), px, n);
}

bool lcd_second_grid(void) { return display_second_filter() && lcd_grid(); }

#ifdef __ANDROID__
#include <jni.h>

JNIEXPORT jintArray JNICALL Java_io_github_saschb2b_cyberworldendless_SecondScreen_nativeLcd3x(JNIEnv *env, jclass cls, jint k);

static uint32_t times(uint32_t colour, int shift, uint8_t f) { return (((colour >> shift & 255) * f + 127) / 255) << shift; }

/* LCD 3x's factors over one of the picture's pixels, shown `k` times as
 * large (lcd_grid.h): k x k ARGB colours for Java to repeat over the display */
JNIEXPORT jintArray JNICALL Java_io_github_saschb2b_cyberworldendless_SecondScreen_nativeLcd3x(JNIEnv *env, jclass cls, jint k) {
	enum { MOST = 32 };
	uint32_t columns[MOST];
	uint8_t rows[MOST];
	jint cell[MOST * MOST];
	SDL_PixelFormat *argb = k >= 1 && k <= MOST ? SDL_AllocFormat(SDL_PIXELFORMAT_ARGB8888) : NULL;
	jintArray a = argb ? (*env)->NewIntArray(env, k * k) : NULL;
	(void)cls;
	if (a) {
		lcd_grid_factors(argb, &(SDL_Rect){ 0, 0, k, k }, 1, 1, columns, rows);
		for (int i = 0; i < k * k; ++i) {
			uint32_t c = columns[i % k];
			uint8_t f = rows[i / k];
			cell[i] = (jint)(0xFF000000u | times(c, 16, f) | times(c, 8, f) | times(c, 0, f));
		}
		(*env)->SetIntArrayRegion(env, a, 0, k * k, cell);
	}
	SDL_FreeFormat(argb);
	return a;
}
#endif
