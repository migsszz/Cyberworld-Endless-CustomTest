/* title_hack.h. SF Black Ace's picture is one layer in 224 colours in no
 * order, so its logo is told by what the colours are: a glow of light blue
 * (SF Red Joker's: of orange) goes all the way round it, and the starfield outside is black and green
 * (docs/rom/rom-hacks.md, Its title). */
#include "title_hack.h"

#include <string.h>

#include "rom.h"

enum { W = 240, H = 160, ROW = 256, UP = 16 };
enum { NUMBER_X = 215, NUMBER_Y = 65, NUMBER_LEFT = 180 };   /* a point of its 3, red or blue, and what is left of the 3 */

typedef struct { int r, g, b; } Rgb5;
enum { OUTSIDE = 1, TAKEN };

static uint8_t mark[H][ROW];
static uint16_t stack[H * W];

static Rgb5 colour(uint8_t v) {
	uint16_t c = rom_u16(R.layout->title.bg_pal + (uint32_t)v * 2);
	return (Rgb5){ c & 31, c >> 5 & 31, c >> 10 & 31 };
}

/* the glow, or the red letters: what the starfield has none of */
static bool of_logo(uint8_t v) {
	Rgb5 c = colour(v);
	return (c.b >= 12 && c.b > c.g) || (c.r >= 14 && c.r > c.g + 6);
}

static bool blue;   /* the number is SF Red Joker's, blue on an orange glow */

/* the number's red, or blue, and its black outline */
static bool of_number(uint8_t v) {
	Rgb5 c = colour(v);
	return (blue ? c.b > c.r + 10 : c.r > c.g + 6 && c.r > c.b + 6) || c.r + c.g + c.b < 24;
}

bool title_hack_dark(uint8_t v) {
	Rgb5 c = colour(v);
	return c.r + c.g + c.b < 24;
}

/* Marks `as` what is reached from (x, y) over unmarked pixels that `on`
 * takes (or, `off`, does not), no further left than `left`; how many */
static int flood(uint8_t logo[H][ROW], int x, int y, int left, uint8_t as, bool (*on)(uint8_t), bool off) {
	static const int step[4][2] = { { 1, 0 }, { -1, 0 }, { 0, 1 }, { 0, -1 } };
	int n = 0, count = 0;
	if (mark[y][x] || (on && on(logo[y][x]) == off)) return 0;
	mark[y][x] = as;
	stack[n++] = (uint16_t)(y * W + x);
	while (n) {
		int at = stack[--n];
		++count;
		for (int i = 0; i < 4; ++i) {
			int u = at % W + step[i][0], v = at / W + step[i][1];
			if (u < left || u >= W || v < 0 || v >= H || mark[v][u] || (on && on(logo[v][u]) == off)) continue;
			mark[v][u] = as;
			stack[n++] = (uint16_t)(v * W + u);
		}
	}
	return count;
}

/* The number out: the glow drawn over it, each row's from its right end */
static void number_out(uint8_t logo[H][ROW]) {
	memset(mark, 0, sizeof mark);
	blue = colour(logo[NUMBER_Y][NUMBER_X]).b > colour(logo[NUMBER_Y][NUMBER_X]).r;
	if (!flood(logo, NUMBER_X, NUMBER_Y, NUMBER_LEFT, TAKEN, of_number, false)) return;
	for (int y = 0; y < H; ++y) {
		uint8_t glow = 0;
		for (int x = W - 1; x >= NUMBER_LEFT; --x) {
			if (!mark[y][x]) { if (logo[y][x]) glow = logo[y][x]; }
			else logo[y][x] = glow;
		}
	}
}

void title_hack_logo(uint8_t logo[H][ROW]) {
	memset(mark, 0, sizeof mark);
	for (int x = 0; x < W; ++x) flood(logo, x, 0, 0, OUTSIDE, of_logo, true), flood(logo, x, H - 1, 0, OUTSIDE, of_logo, true);
	for (int y = 0; y < H; ++y) flood(logo, 0, y, 0, OUTSIDE, of_logo, true), flood(logo, W - 1, y, 0, OUTSIDE, of_logo, true);
	/* (stars are left too, each by itself: the logo is the largest piece) */
	int most = 0, best = 0, piece = TAKEN;
	for (int y = 0; y < H; ++y)
		for (int x = 0; x < W && piece < 255; ++x) {
			if (mark[y][x]) continue;
			int n = flood(logo, x, y, 0, (uint8_t)piece, NULL, false);
			if (n > most) most = n, best = piece;
			++piece;
		}
	for (int y = 0; y < H; ++y)
		for (int x = 0; x < ROW; ++x)
			if (x >= W || mark[y][x] != best) logo[y][x] = 0;
	number_out(logo);
	memmove(logo[0], logo[UP], sizeof logo[0] * (H - UP));
	memset(logo[H - UP], 0, sizeof logo[0] * UP);
}
