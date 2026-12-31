/* A look's colours for one of MegaMan's arts (look_apply.h's
 * look_palette_of; docs/game/looks.md, How a pick colours a ramp), from
 * BN6's own bytes in the player's ROM image (R.data, never the core's copy
 * a look was written to): pure, so the Square's peers and a NetBattle's two
 * sides take the same bytes on any system.
 *
 * A pick sets a channel's average: the ramp's mean hue, saturation and
 * value (of BN6's plain palette) become the pick's, and each shade keeps
 * its place around that mean: its hue offset; its saturation scaled by the
 * pick's over the mean's; its value levelled (below the mean scaled toward
 * 0, above it toward full, so a light pick keeps its highlights). So a
 * blue pick near BN6's own gives BN6's ramp back, a pale one a pale ramp,
 * and a grey, white or black pick (no saturation) a shaded grey, white or
 * black: its saturation and value come from the pick, its shading from
 * BN6. The arithmetic is integer. */
#include "look_apply.h"

#include <string.h>

#include "bn6.h"
#include "rom.h"

#define ONE 4096                 /* fixed point: saturation and value 0 .. ONE, hue 0 .. 6 * ONE */
#define HUES (6 * ONE)
#define GBA_ROM 0x08000000u

typedef struct { uint8_t first, last; } Span;   /* a ramp's indexes, {0, 0} none (index 0 is clear) */
typedef struct { int h, s, v; } Hsv;

/* Each art's indexes by channel (armour, suit, accent), and the palette its
 * means are taken from (battle palettes 1 and 4 follow palette 0's) */
static const struct {
	Span ramp[LOOK_CHANNELS];
} arts[LOOK_SPRITE_COUNT] = {
	[LOOK_SPRITE_BATTLE] = { { { BN6_LOOK_ARMOUR_FIRST, BN6_LOOK_ARMOUR_LAST }, { BN6_LOOK_SUIT_FIRST, BN6_LOOK_SUIT_LAST }, { BN6_LOOK_GOLD, BN6_LOOK_GOLD } } },
	[LOOK_SPRITE_BATTLE_PALE] = { { { BN6_LOOK_ARMOUR_FIRST, BN6_LOOK_ARMOUR_LAST }, { BN6_LOOK_SUIT_FIRST, BN6_LOOK_SUIT_LAST }, { BN6_LOOK_GOLD, BN6_LOOK_GOLD } } },
	[LOOK_SPRITE_BATTLE_SYNCHRO] = { { { BN6_LOOK_ARMOUR_FIRST, BN6_LOOK_ARMOUR_LAST }, { BN6_LOOK_SUIT_FIRST, BN6_LOOK_SUIT_LAST }, { BN6_LOOK_GOLD, BN6_LOOK_GOLD } } },
	[LOOK_SPRITE_FIELD] = { { { BN6_LOOK_FIELD_BLUE_FIRST, BN6_LOOK_FIELD_SUIT_FIRST - 1 }, { BN6_LOOK_FIELD_SUIT_FIRST, BN6_LOOK_FIELD_BLUE_LAST }, { BN6_LOOK_FIELD_GOLD, BN6_LOOK_FIELD_GOLD } } },
	[LOOK_SPRITE_MUGSHOT] = { { { BN6_LOOK_MUGSHOT_BLUE_FIRST, BN6_LOOK_MUGSHOT_BLUE_LAST }, { 0, 0 }, { BN6_LOOK_MUGSHOT_GOLD, BN6_LOOK_MUGSHOT_GOLD } } },
	[LOOK_SPRITE_FACE] = { { { BN6_LOOK_FACE_BLUE_FIRST, BN6_LOOK_FACE_BLUE_LAST }, { 0, 0 }, { 0, 0 } } },
};

/* ---- colour arithmetic, integer ---- */

static int up(int c5) { return c5 * ONE / 31; }
static int down(int x) { return (x * 31 + ONE / 2) / ONE; }

static Hsv hsv_of(uint16_t c) {
	int r = up(c & 31), g = up(c >> 5 & 31), b = up(c >> 10 & 31);
	int mx = r > g ? (r > b ? r : b) : (g > b ? g : b), mn = r < g ? (r < b ? r : b) : (g < b ? g : b), d = mx - mn;
	Hsv o = { 0, mx ? d * ONE / mx : 0, mx };
	if (!d) return o;
	if (mx == r) o.h = (g - b) * ONE / d;
	else if (mx == g) o.h = 2 * ONE + (b - r) * ONE / d;
	else o.h = 4 * ONE + (r - g) * ONE / d;
	if (o.h < 0) o.h += HUES;
	return o;
}

static uint16_t rgb_of(Hsv c) {
	int h = ((c.h % HUES) + HUES) % HUES, i = h / ONE, f = h % ONE, v = c.v, s = c.s;
	int p = v * (ONE - s) / ONE, q = v * (ONE - s * f / ONE) / ONE, t = v * (ONE - s * (ONE - f) / ONE) / ONE;
	int rgb[6][3] = { { v, t, p }, { q, v, p }, { p, v, t }, { p, q, v }, { t, p, v }, { v, p, q } };
	return (uint16_t)(down(rgb[i][0]) | down(rgb[i][1]) << 5 | down(rgb[i][2]) << 10);
}

/* A hue's offset from `from`, wrapped into half a turn either way */
static int hue_off(int h, int from) {
	int d = h - from;
	while (d >= HUES / 2) d -= HUES;
	while (d < -HUES / 2) d += HUES;
	return d;
}

/* x placed around the mean m as t places the mean (0 and ONE stay) */
static int level(int x, int m, int t) {
	if (m <= 0) return t;
	if (m >= ONE) return x * t / ONE;
	return x <= m ? x * t / m : t + (x - m) * (ONE - t) / (ONE - m);
}

/* x scaled as t scales the mean, held at ONE: a saturation, which a grey
 * pick (t 0) takes to none in every shade, its hue then meaningless */
static int scale(int x, int m, int t) {
	if (m <= 0) return t;
	int y = x * t / m;
	return y > ONE ? ONE : y;
}

/* A shade at its place around the mean, the mean now the pick */
static Hsv placed(Hsv o, Hsv mean, Hsv pick) {
	return (Hsv){ pick.h + hue_off(o.h, mean.h), scale(o.s, mean.s, pick.s), level(o.v, mean.v, pick.v) };
}

/* ---- BN6's own palettes ---- */

static bool rom_pal(uint32_t at, uint16_t out[16]) {
	if (!R.data || at < GBA_ROM || at + 32 > GBA_ROM + ROM_SIZE) return false;
	const uint8_t *p = R.data + (at - GBA_ROM);
	for (int i = 0; i < 16; ++i) out[i] = (uint16_t)(p[2 * i] | p[2 * i + 1] << 8);
	return true;
}

/* Whether what a word of the ROM names is a hack's own, past the cartridge's
 * 8 MB: its sprites and its code each play or not (rom_hack_parts.h) */
static bool moved(uint32_t word) { return R.layout && R.layout->hack && (rom_u32(word - GBA_ROM) & 0x7FFFFFFFu) >= GBA_ROM + GBA_ROM_SIZE; }

/* A hack's own: its first frame's palettes, by the sprite's word in its
 * list (his art moved past the cartridge's 8 MB) */
static uint32_t moved_pals(uint32_t word) {
	uint32_t data = rom_u32(word - GBA_ROM) + 4, frame = data + rom_u32(data - GBA_ROM);
	return data + rom_u32(frame - GBA_ROM + BN6_LOOK_FRAME_PALS) + 4;
}

static uint32_t battle_pals(void) { return moved(BN6_LOOK_BATTLE_WORD) ? moved_pals(BN6_LOOK_BATTLE_WORD) : BN6_LOOK_BATTLE_PALS; }

uint32_t look_palette_at(int which) {
	switch (which) {
	case LOOK_SPRITE_BATTLE: return battle_pals() + BN6_LOOK_PAL_PLAIN * BN6_LOOK_PAL_SIZE;
	case LOOK_SPRITE_BATTLE_PALE: return battle_pals() + BN6_LOOK_PAL_PALE * BN6_LOOK_PAL_SIZE;
	case LOOK_SPRITE_BATTLE_SYNCHRO: return battle_pals() + BN6_LOOK_PAL_SYNCHRO * BN6_LOOK_PAL_SIZE;
	case LOOK_SPRITE_FIELD: return moved(BN6_LOOK_FIELD_WORD) ? moved_pals(BN6_LOOK_FIELD_WORD) : BN6_LOOK_FIELD_PALS;
	case LOOK_SPRITE_MUGSHOT: return moved(BN6_LOOK_MUGSHOT_WORD) ? moved_pals(BN6_LOOK_MUGSHOT_WORD) : BN6_LOOK_MUGSHOT_PAL;
	case LOOK_SPRITE_FACE: return moved(BN6_FACE_PALS_REF) ? rom_u32(BN6_FACE_PALS_REF - GBA_ROM) : BN6_FACE_PALS;
	default: return 0;
	}
}

/* The palette a sprite's means are taken from: battle's plain one for its three */
static int base_of(int which) {
	return which == LOOK_SPRITE_BATTLE_PALE || which == LOOK_SPRITE_BATTLE_SYNCHRO ? LOOK_SPRITE_BATTLE : which;
}

uint16_t look_ramp(int which, int ch) {
	if (which < 0 || which >= LOOK_SPRITE_COUNT || ch < 0 || ch >= LOOK_CHANNELS) return 0;
	static const uint32_t words[] = { [LOOK_SPRITE_BATTLE] = BN6_LOOK_BATTLE_WORD, [LOOK_SPRITE_FIELD] = BN6_LOOK_FIELD_WORD,
		[LOOK_SPRITE_MUGSHOT] = BN6_LOOK_MUGSHOT_WORD, [LOOK_SPRITE_FACE] = BN6_FACE_PALS_REF };
	if (moved(words[base_of(which)])) return R.layout->hack->look[base_of(which)][ch];
	Span sp = arts[which].ramp[ch];
	return sp.first ? (uint16_t)((2u << sp.last) - (1u << sp.first)) : 0;
}

/* One channel's ramp in `pal` coloured by pick `c`, its means from `base` */
static void colour_ramp(uint16_t pal[16], const uint16_t base[16], uint16_t ramp, uint16_t c) {
	int n = 0, first_h = 0, dh = 0, s = 0, v = 0;
	for (int i = 1; i < 16; ++i) {
		if (!(ramp >> i & 1)) continue;
		Hsv o = hsv_of(base[i]);
		if (!n++) first_h = o.h;
		dh += hue_off(o.h, first_h);
		s += o.s;
		v += o.v;
	}
	if (!n) return;
	Hsv mean = { first_h + dh / n, s / n, v / n }, pick = hsv_of(c);
	for (int i = 1; i < 16; ++i)
		if (ramp >> i & 1) pal[i] = rgb_of(placed(hsv_of(pal[i]), mean, pick));
}

bool look_palette_of(const Look *look, int which, uint16_t out16[16]) {
	uint16_t pal[16], base[16];
	if (which < 0 || which >= LOOK_SPRITE_COUNT || !rom_pal(look_palette_at(which), pal) || !rom_pal(look_palette_at(base_of(which)), base))
		return false;
	for (int ch = 0; look && look_valid(look) && ch < LOOK_CHANNELS; ++ch) {
		uint16_t ramp = look_ramp(which, ch);
		if (!ramp || look->palette[ch] == LOOK_NONE) continue;
		colour_ramp(pal, base, ramp, looks_colour(look->palette[ch], look->colour[ch]));
	}
	memcpy(out16, pal, sizeof pal);
	return true;
}

/* ---- a picture of him that none of BN6's palettes colours ---- */

#define DEG(x) ((x) * ONE / 60)
#define PCT(x) ((x) * ONE / 100)

static int least(int a, int b) { return a < b ? a : b; }
static int most(int a, int b) { return a > b ? a : b; }
static int held(int x) { return most(0, least(x, ONE)); }
/* None of it at `from`, all of it at `to`, straight between */
static int between(int x, int from, int to) { return held((x - from) * ONE / (to - from)); }

/* What share of a colour each channel has. The colours stand in no order
 * and run from one part of him into the next, so none is wholly one
 * channel's while its neighbour is another's: two shades side by side stay
 * so in any look. Armour is the blue that keeps its colour in shadow, the
 * suit black and navy, gold runs from amber to cream. Skin, eyes and red
 * have none, and an outline stays dark whatever he wears. */
static void shares_of(Hsv o, int share[LOOK_CHANNELS]) {
	int drawn = between(o.v, PCT(3), PCT(13)), pale = most(o.v - PCT(50), 0) / 2;
	int blue = least(between(o.h, DEG(185), DEG(195)), between(o.h, DEG(276), DEG(266)));
	int plate = held((o.s - PCT(64) + pale) * 25 / 3 + least(DEG(224) - o.h, DEG(8)) * 6);
	int navy = least(between(o.s, PCT(12), PCT(22)), between(o.v, PCT(68), PCT(56)));
	int black = least(between(o.s, PCT(20), PCT(12)), between(o.v, PCT(24), PCT(18)));
	int warm = least(between(o.h, DEG(9), DEG(14)), between(o.h, DEG(68), DEG(62)));
	int amber = least(between(o.s, PCT(66), PCT(74)), between(o.v, PCT(30), PCT(45)));
	int cream = least(between(o.h, DEG(37), DEG(42)), least(between(o.s, PCT(12), PCT(20)), between(o.v, PCT(75), PCT(90))));
	share[LOOK_ARMOUR] = least(drawn, blue * plate / ONE);
	share[LOOK_SUIT] = least(drawn, most(blue * least(ONE - plate, navy) / ONE, black));
	share[LOOK_ACCENT] = least(drawn, warm * most(amber, cream) / ONE);
}

/* A colour as its channel's ramp has it: the suit's black has no hue to
 * turn, so it is taken for the navy it stands beside */
static Hsv as_of(Hsv o, int channel) {
	const int hue = 4 * ONE - ONE / 8, full = ONE / 2;
	if (channel != LOOK_SUIT) return o;
	return (Hsv){ hue + hue_off(o.h, hue) * least(o.s, full) / full, most(o.s, full), o.v };
}

void look_picture(const Look *look, uint16_t *colours, int n) {
	Hsv mean[LOOK_CHANNELS];
	int share[LOOK_CHANNELS];
	if (!look || !look_valid(look)) return;
	for (int ch = 0; ch < LOOK_CHANNELS; ++ch) {
		static const int about[LOOK_CHANNELS] = { DEG(212), DEG(232), DEG(42) };
		int all = 0, h = 0, s = 0, v = 0;
		for (int i = 0; i < n; ++i) {
			Hsv o = as_of(hsv_of(colours[i]), ch);
			shares_of(hsv_of(colours[i]), share);
			int part = share[ch] / 64;
			all += part;
			h += hue_off(o.h, about[ch]) * part;
			s += o.s * part;
			v += o.v * part;
		}
		mean[ch] = all ? (Hsv){ about[ch] + h / all, s / all, v / all } : (Hsv){ about[ch], ONE, ONE };
	}
	for (int i = 0; i < n; ++i) {
		int left = ONE, sum[3] = { ONE / 2, ONE / 2, ONE / 2 };
		shares_of(hsv_of(colours[i]), share);
		for (int ch = 0; ch <= LOOK_CHANNELS; ++ch) {
			bool rest = ch == LOOK_CHANNELS;
			if (!rest && look->palette[ch] == LOOK_NONE) continue;
			int part = rest ? left : share[ch];
			uint16_t c = rest ? colours[i] : rgb_of(placed(as_of(hsv_of(colours[i]), ch), mean[ch], hsv_of(looks_colour(look->palette[ch], look->colour[ch]))));
			for (int k = 0; k < 3; ++k) sum[k] += (c >> 5 * k & 31) * part;
			left -= part;
		}
		colours[i] = (uint16_t)(sum[0] / ONE | sum[1] / ONE << 5 | sum[2] / ONE << 10);
	}
}
