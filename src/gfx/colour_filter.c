/* colour_filter.h. The shares were fitted to BN6's own colours: the
 * NaviCust's six, the Mystery Data's four and the pairs that meet in 659
 * frames of the game, seen through a simulation of each eye (Vienot 1999,
 * Brettel 1997). docs/game/accessibility.md has the numbers. */
#include "colour_filter.h"

#include <math.h>
#include <stdbool.h>

#include "assist.h"

/* What a filter adds to a colour's light at its full strength: for each
 * channel out, a share of the red, the green and the blue in. A row's shares
 * come to 0, so a grey gets nothing. */
static const float shares[COLOUR_FILTER_COUNT][3][3] = {
	/* (red and green look alike: how much greener than red a colour is goes into its blue) */
	[COLOUR_FILTER_PROTAN] = { { 0 }, { 0 }, { -0.5f, 0.5f, 0 } },
	[COLOUR_FILTER_DEUTAN] = { { 0 }, { -0.1f, 0.1f, 0 }, { -0.35f, 0.35f, 0 } },
	/* (blue and green look alike, as do yellow and white: into the red, most of it) */
	[COLOUR_FILTER_TRITAN] = { { 0, 0.4f, -0.4f }, { -0.15f, 0, 0.15f }, { -0.3f, 0.3f, 0 } },
};

/* sRGB's curve both ways, each worked out once: a channel's light, and the
 * channel a light shows as */
#define STEPS 4095
static float light[256];
static uint8_t channel[STEPS + 1];

static void curves(void) {
	static bool made;
	if (made) return;
	for (int i = 0; i < 256; ++i) {
		float v = (float)i / 255.0f;
		light[i] = v <= 0.04045f ? v / 12.92f : powf((v + 0.055f) / 1.055f, 2.4f);
	}
	for (int i = 0; i <= STEPS; ++i) {
		float v = (float)i / STEPS;
		channel[i] = (uint8_t)(255.0f * (v <= 0.0031308f ? v * 12.92f : 1.055f * powf(v, 1.0f / 2.4f) - 0.055f) + 0.5f);
	}
	made = true;
}

unsigned colour_filter_number(ColourFilter f, int percent) {
	if ((unsigned)f >= COLOUR_FILTER_COUNT || f == COLOUR_FILTER_OFF || percent <= 0) return 0;
	return (unsigned)(percent < 100 ? percent : 100) * COLOUR_FILTER_COUNT + f;
}

unsigned colour_filter_now(void) {
	_Static_assert((int)COLOUR_FILTER_COUNT == ASSIST_COLOURS_TRITAN + 1, "a filter for each of the line's choices");
	return colour_filter_number((ColourFilter)assist_now(ASSIST_COLOURS), assist_percent(ASSIST_STRENGTH));
}

uint32_t colour_filter_argb(unsigned number, uint32_t c) {
	unsigned r = c >> 16 & 0xFF, g = c >> 8 & 0xFF, b = c & 0xFF;
	if (!number || (r == g && g == b)) return c;
	curves();
	const float strength = (float)(number / COLOUR_FILTER_COUNT) / 100.0f;
	const float in[3] = { light[r], light[g], light[b] };
	uint32_t out = c >> 24;
	for (int k = 0; k < 3; ++k) {
		const float *s = shares[number % COLOUR_FILTER_COUNT][k];
		float v = in[k] + strength * (s[0] * in[0] + s[1] * in[1] + s[2] * in[2]);
		v = v < 0.0f ? 0.0f : v > 1.0f ? 1.0f : v;
		out = out << 8 | channel[(int)(v * STEPS + 0.5f)];
	}
	return out;
}

void colour_filter_pixels(unsigned number, uint32_t *px, int n) {
	if (!number) return;
	for (int i = 0; i < n; ++i) px[i] = colour_filter_argb(number, px[i]);
}
