/* crossmod.h's crossmod_tint: a character's colours in a Cross. What he
 * wears is the hue most of him has: that turns to the Cross's, each
 * shade as far from the rest as it was. Skin, greys, blacks, whites and his
 * other colours (hair, trim) are his own. */
#include <math.h>

#include "crossmod.h"

#define WORN 35.0f   /* degrees either way of a hue that are one colour's shades */
typedef struct { float h, s, v; } Hsv;

static Hsv hsv(float r, float g, float b) {
	float hi = fmaxf(r, fmaxf(g, b)), lo = fminf(r, fminf(g, b)), d = hi - lo, h = 0;
	if (d > 0) h = hi == r ? fmodf((g - b) / d + 6, 6) : hi == g ? (b - r) / d + 2 : (r - g) / d + 4;
	return (Hsv){ h * 60, hi > 0 ? d / hi : 0, hi };
}

static uint16_t bgr(Hsv c) {
	float f[3];
	for (int i = 0; i < 3; ++i) {
		float k = fmodf((float)(5 - 2 * i) + c.h / 60, 6);
		f[i] = c.v - c.v * c.s * fmaxf(0, fminf(1, fminf(k, 4 - k)));
	}
	return (uint16_t)((unsigned)(f[0] * 31 + 0.5f) | (unsigned)(f[1] * 31 + 0.5f) << 5 | (unsigned)(f[2] * 31 + 0.5f) << 10);
}

static float apart(float a, float b) {
	float d = fabsf(a - b);
	return d > 180 ? 360 - d : d;
}

static bool coloured(Hsv c) {
	bool skin = c.h >= 5 && c.h <= 40 && c.s >= 0.2f && c.s <= 0.72f && c.v >= 0.4f;
	return c.s >= (c.v < 0.3f ? 0.5f : 0.3f) && c.v >= 0.12f && !skin;
}

/* how much of him ink `c` is, `n` of his pixels: hair is long, and no armour, so its yellows are worth half */
static float worth(Hsv c, uint32_t n) { return c.s * c.v * (float)n * (c.h > 30 && c.h < 62 ? 0.5f : 1); }

void crossmod_tint(const uint16_t pal[16], const uint32_t pixels[16], uint32_t rgb, uint16_t out[16]) {
	Hsv c[16], to = hsv((float)(rgb >> 16 & 255) / 255, (float)(rgb >> 8 & 255) / 255, (float)(rgb & 255) / 255);
	float most = 0, hue = 0, s = 0, v = 0;
	int worn = 0;
	for (int i = 0; i < 16; ++i) {
		c[i] = hsv((float)(pal[i] & 31) / 31, (float)(pal[i] >> 5 & 31) / 31, (float)(pal[i] >> 10 & 31) / 31);
		out[i] = pal[i];
	}
	for (int i = 1; i < 16; ++i) {
		float sum = 0;
		for (int j = 1; coloured(c[i]) && j < 16; ++j)
			if (coloured(c[j]) && apart(c[i].h, c[j].h) <= WORN) sum += worth(c[j], pixels[j]);
		if (sum > most) { most = sum; hue = c[i].h; }
	}
	for (int i = 1; i < 16; ++i)
		if (most > 0 && coloured(c[i]) && apart(c[i].h, hue) <= WORN) { s += c[i].s; v += c[i].v; ++worn; }
	for (int i = 1; worn && i < 16; ++i) {
		if (!coloured(c[i]) || apart(c[i].h, hue) > WORN) continue;
		/* (its strength the Cross's; its light halfway there) */
		float light = (1 + to.v * (float)worn / v) / 2;
		out[i] = bgr((Hsv){ to.h, fminf(1, c[i].s * to.s * (float)worn / s), fminf(1, c[i].v * light) });
	}
}
