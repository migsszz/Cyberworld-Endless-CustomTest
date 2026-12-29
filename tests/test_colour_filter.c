/* Options' Colour filter (src/gfx/colour_filter.c, docs/game/accessibility.md):
 * the colours BN6 tells things apart by, seen by a simulated eye that takes
 * some of them for one another, without the filter and with it; greys left
 * alone; and the picture shown through it (src/gfx/lcd_frame.c).
 *
 * The eyes are those of Vienot, Brettel and Mollon 1999 (red and green) and
 * Brettel, Vienot and Mollon 1997 (blue), over sRGB's light, with the numbers
 * of libDaltonLens (public domain). */
#include "test_colour_filter.h"

#include <math.h>
#include <stdio.h>

#include "assist.h"
#include "colour_filter.h"
#include "lcd_frame.h"

static int failures;
#define CHECK(cond, ...) do { if (!(cond)) { ++failures; printf("FAIL %s:%d: ", __FILE__, __LINE__); printf(__VA_ARGS__); printf("\n"); } } while (0)

typedef struct { double v[3]; } Light;

static Light light_of(uint32_t c) {
	Light l;
	for (int k = 0; k < 3; ++k) {
		double s = (c >> (16 - 8 * k) & 0xFF) / 255.0;
		l.v[k] = s <= 0.04045 ? s / 12.92 : pow((s + 0.055) / 1.055, 2.4);
	}
	return l;
}

static Light mixed(const double m[3][3], Light a) {
	Light o;
	for (int k = 0; k < 3; ++k) {
		o.v[k] = m[k][0] * a.v[0] + m[k][1] * a.v[1] + m[k][2] * a.v[2];
		o.v[k] = o.v[k] < 0 ? 0 : o.v[k] > 1 ? 1 : o.v[k];
	}
	return o;
}

/* What an eye without red's, green's or blue's cones makes of a light */
static Light seen(ColourFilter eye, Light a) {
	static const double red[3][3] = { { 0.11238, 0.88762, 0 }, { 0.11238, 0.88762, 0 }, { 0.00401, -0.00401, 1 } };
	static const double green[3][3] = { { 0.29275, 0.70725, 0 }, { 0.29275, 0.70725, 0 }, { -0.02234, 0.02234, 1 } };
	static const double blue[2][3][3] = { { { 1.01277, 0.13548, -0.14826 }, { -0.01243, 0.86812, 0.14431 }, { 0.07589, 0.80500, 0.11911 } },
		{ { 0.93678, 0.18979, -0.12657 }, { 0.06154, 0.81526, 0.12320 }, { -0.37562, 1.12767, 0.24796 } } };
	if (eye == COLOUR_FILTER_OFF) return a;
	if (eye != COLOUR_FILTER_TRITAN) return mixed(eye == COLOUR_FILTER_PROTAN ? red : green, a);
	return mixed(blue[a.v[0] * 0.03901 - a.v[1] * 0.02788 - a.v[2] * 0.01113 < 0], a);
}

/* CIE's L*a*b*, where a distance of 2 or 3 is the least an eye tells */
static Light lab(Light a) {
	static const double xyz[3][3] = { { 0.4124564 / 0.95047, 0.3575761 / 0.95047, 0.1804375 / 0.95047 }, { 0.2126729, 0.7151522, 0.0721750 },
		{ 0.0193339 / 1.08883, 0.1191920 / 1.08883, 0.9503041 / 1.08883 } };
	Light f = mixed(xyz, a);
	for (int k = 0; k < 3; ++k) f.v[k] = f.v[k] > 0.008856 ? cbrt(f.v[k]) : 7.787 * f.v[k] + 16 / 116.0;
	return (Light){ { 116 * f.v[1] - 16, 500 * (f.v[0] - f.v[1]), 200 * (f.v[1] - f.v[2]) } };
}

static double apart(ColourFilter eye, unsigned filter, uint32_t a, uint32_t b) {
	Light x = lab(seen(eye, light_of(colour_filter_argb(filter, a)))), y = lab(seen(eye, light_of(colour_filter_argb(filter, b))));
	return sqrt(pow(x.v[0] - y.v[0], 2) + pow(x.v[1] - y.v[1], 2) + pow(x.v[2] - y.v[2], 2));
}

/* The two of `n` colours an eye tells apart worst */
static double worst(ColourFilter eye, unsigned filter, const uint32_t *c, int n) {
	double least = 1e9;
	for (int i = 0; i < n; ++i)
		for (int k = i + 1; k < n; ++k) least = fmin(least, apart(eye, filter, c[i], c[k]));
	return least;
}

/* A NaviCust block's colours (white, yellow, pink, red, blue, green) and the
 * Mystery Data's (green, blue, purple and the Red Data) */
static const uint32_t blocks[6] = { 0xFFFFFFFF, 0xFFEFF700, 0xFFFF94E7, 0xFFE70000, 0xFF1063FF, 0xFF00EF10 };
static const uint32_t crystals[4] = { 0xFF6BD600, 0xFF00CECE, 0xFFA55AC6, 0xFFCE0029 };

/* The pairs an eye takes for one another come apart, and nothing the game
 * tells by its colour comes too close in their place. */
static void test_codes(void) {
	static const struct { ColourFilter eye; const char *pair; uint32_t a, b; double from, to; } mixed_up[] = {
		{ COLOUR_FILTER_PROTAN, "without red, a yellow and a green block", 0xFFEFF700, 0xFF00EF10, 10, 40 },
		{ COLOUR_FILTER_DEUTAN, "without green, a yellow and a green block", 0xFFEFF700, 0xFF00EF10, 25, 45 },
		{ COLOUR_FILTER_TRITAN, "without blue, a white and a yellow block", 0xFFFFFFFF, 0xFFEFF700, 12, 17 },
		{ COLOUR_FILTER_TRITAN, "without blue, green and blue Mystery Data", 0xFF6BD600, 0xFF00CECE, 18, 30 },
	};
	for (size_t i = 0; i < sizeof mixed_up / sizeof *mixed_up; ++i) {
		double from = apart(mixed_up[i].eye, 0, mixed_up[i].a, mixed_up[i].b), last = from;
		for (int percent = 25; percent <= 100; percent += 25) {
			double now = apart(mixed_up[i].eye, colour_filter_number(mixed_up[i].eye, percent), mixed_up[i].a, mixed_up[i].b);
			CHECK(now > last, "%s: %.1f apart at %d%%, %.1f before it", mixed_up[i].pair, now, percent, last);
			last = now;
		}
		CHECK(from <= mixed_up[i].from && last >= mixed_up[i].to, "%s: %.1f apart, and %.1f with the filter", mixed_up[i].pair, from, last);
	}
	for (int eye = COLOUR_FILTER_PROTAN; eye < COLOUR_FILTER_COUNT; ++eye) {
		unsigned all = colour_filter_number((ColourFilter)eye, 100);
		double b = worst((ColourFilter)eye, all, blocks, 6), c = worst((ColourFilter)eye, all, crystals, 4);
		CHECK(b >= 17 && c >= 28, "filter %d: two blocks %.1f apart, two crystals %.1f", eye, b, c);
	}
}

/* Greys, black to white, stay as they are, and a colour's alpha; nothing
 * changes without a filter or a strength. */
static void test_greys(void) {
	for (int f = COLOUR_FILTER_OFF; f < COLOUR_FILTER_COUNT; ++f)
		for (int percent = 0; percent <= 100; percent += 25) {
			unsigned n = colour_filter_number((ColourFilter)f, percent);
			CHECK((n == 0) == (f == COLOUR_FILTER_OFF || percent == 0) && n < COLOUR_FILTER_NUMBERS, "filter %d at %d%% is number %u", f, percent, n);
			for (uint32_t v = 0; v < 256; ++v) CHECK(colour_filter_argb(n, 0x80000000u | v * 0x10101u) == (0x80000000u | v * 0x10101u), "filter %d at %d%% tints grey %u", f, percent, v);
			CHECK(colour_filter_argb(n, 0x400FA0C8u) >> 24 == 0x40, "filter %d takes a colour's alpha", f);
		}
	CHECK(colour_filter_argb(0, 0xFF00EF10u) == 0xFF00EF10u, "no filter changes a colour");
}

/* (the core's picture has red in its low byte) */
static uint32_t turned(uint32_t c) { return (c & 0xFF00FF00u) | (c & 0xFFu) << 16 | (c >> 16 & 0xFFu); }

static uint32_t through_picture(uint32_t argb) {
	uint32_t px[1] = { turned(argb) };
	lcd_frame(px, 1, true);
	return turned(px[0]);
}

/* The picture and what is drawn over it take the player's filter, alone and
 * over Colour correction, as soon as the line is turned */
static void test_picture(void) {
	const uint32_t green = 0xFF00EF10u, white = 0xFFFFFFFFu;
	CHECK(!lcd_colours() && !lcd_frame_on() && through_picture(green) == green, "a picture changes as the game comes");
	assist_set(ASSIST_COLOURS, ASSIST_COLOURS_DEUTAN);
	unsigned n = colour_filter_now(), alone = lcd_colours();
	CHECK(n == colour_filter_number(COLOUR_FILTER_DEUTAN, 100) && alone == LCD_COLOURS(LCD_COLOUR_OFF, n) && lcd_frame_on(), "the line turned is no filter (%u, %u)", n, alone);
	CHECK(through_picture(green) == colour_filter_argb(n, green) && lcd_correct_argb(green) == colour_filter_argb(n, green), "the filter alone: %08X", through_picture(green));
	CHECK(through_picture(white) == white && lcd_correct_argb(white) == white, "the filter tints white: %08X", through_picture(white));
	assist_read_line("colour_filter_strength", "50");
	CHECK(lcd_colours() != alone && through_picture(green) == colour_filter_argb(colour_filter_number(COLOUR_FILTER_DEUTAN, 50), green), "half the filter: %08X", through_picture(green));
	assist_set(ASSIST_STRENGTH, 0);
	lcd_set_colour(LCD_COLOUR_GBA);
	uint32_t corrected = turned(lcd_shown565(LCD_COLOUR_GBA, 0x0742));
	CHECK(through_picture(green) == colour_filter_argb(n, corrected), "the filter over the correction: %08X, not %08X", through_picture(green), colour_filter_argb(n, corrected));
	/* (in the week's net too: it is the player's eyes, not the game) */
	assist_rest(ASSIST_REST_WEEK, true);
	CHECK(colour_filter_now() == n, "the filter rests");
	assist_rest(ASSIST_REST_WEEK, false);
	assist_set(ASSIST_COLOURS, 0);
	CHECK(through_picture(green) == corrected && lcd_colours() == LCD_COLOURS(LCD_COLOUR_GBA, 0), "the filter stays once it is off: %08X", through_picture(green));
	lcd_set_colour(LCD_COLOUR_OFF);
	CHECK(!lcd_frame_on() && through_picture(green) == green, "all off, and the picture is not the game's");
	/* (blended: the frame before in it, then the filter) */
	assist_set(ASSIST_COLOURS, ASSIST_COLOURS_PROTAN);
	lcd_set_blend(LCD_BLEND_SIMPLE);
	through_picture(white);
	CHECK(through_picture(white) == white, "a still white picture blended is tinted: %08X", through_picture(white));
	lcd_set_blend(LCD_BLEND_OFF);
	assist_set(ASSIST_COLOURS, 0);
}

int test_colour_filter(void) {
	failures = 0;
	test_codes();
	test_greys();
	test_picture();
	return failures;
}
