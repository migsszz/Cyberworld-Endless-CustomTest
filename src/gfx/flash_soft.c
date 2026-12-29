/* flash_soft.h. The light of a picture, and how much of a sudden rise in it
 * is shown. */
#include "flash_soft.h"

#include <math.h>

/* (in shares of a white picture's light: a rise this small shows at once,
 * and more than it comes up by this much a picture) */
#define AT_ONCE 0.03f
#define RISE 0.006f
#define EVERY 7   /* the pixels its light is told by: one in as many, a few in each row, never one column */

/* The mean light of a picture, 0 black to 1 white: each channel's square,
 * near enough to what a screen makes of it, by its share of the eye's */
static float light_of(const PictureInk *px, int n) {
	uint64_t sum = 0;
	int count = 0;
	for (int i = 0; i < n; i += EVERY, ++count) {
		uint32_t c = picture_colour(px[i]), r = c & 0xFF, g = c >> 8 & 0xFF, b = c >> 16 & 0xFF;
		sum += 2126 * r * r + 7152 * g * g + 722 * b * b;
	}
	return count ? (float)((double)sum / count / (10000.0 * 255 * 255)) : 0;
}

int flash_soft_next(FlashSoft *f, const PictureInk *px, int n, bool fresh) {
	if (f->begun && !fresh) return f->dark;
	float light = light_of(px, n);
	float used = f->begun && light > f->used + RISE ? f->used + RISE : light;
	float shown = used + AT_ONCE < light ? used + AT_ONCE : light;
	f->begun = true;
	f->used = used;
	/* (black over it takes the channels down alike, and their light by its square) */
	f->dark = shown < light ? (int)(255 * (1 - sqrtf(shown / light)) + 0.5f) : 0;
	return f->dark;
}

void flash_soft_darken(uint32_t *px, int n, int dark) {
	if (dark <= 0) return;
	uint32_t k = 256u - (uint32_t)(dark > 255 ? 256 : dark + (dark >> 7));
	for (int i = 0; i < n; ++i) {
		uint32_t c = px[i];
		px[i] = (c & 0xFF000000u) | ((c & 0xFF00FFu) * k >> 8 & 0xFF00FFu) | ((c & 0xFF00u) * k >> 8 & 0xFF00u);
	}
}
