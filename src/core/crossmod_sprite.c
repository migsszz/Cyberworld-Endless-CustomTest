/* crossmod_sprite (crossmod.h). A sprite of BN6's (docs/rom/custom-crosses.md): a
 * header of the most tiles a picture has and the count of animations; a
 * word an animation, then its pictures of 20 bytes (tiles, palettes, a part's
 * own steps, its parts, how long and whether it is the last); then what they
 * name. Its sixteen colours are for the whole sprite, so the mod's are cut to
 * fifteen, the two whose joining changes the least made one until they fit,
 * and a shadow like MegaMan's put under him, which a mod leaves to its game. */
#include "crossmod.h"

#include <limits.h>
#include <stdlib.h>
#include <string.h>

#include "bytes.h"
#include "crossmod_make.h"
#include "crossmod_strike.h"

#define BOX_W 256            /* a picture's room round the point he stands on */
#define BOX_H 160
#define FEET_X 128
#define FEET_Y 136
#define TILES_MOST 255       /* a part's first tile is a byte */
#define PARTS_MOST 64
#define MOVE_MOST 120        /* frames a move of his own has at most */
#define ADDED (1 + CROSSMOD_MOVES)   /* animations past MegaMan's: his slash and his moves */
#define SLASH_TIME 28       /* frames the slash has before BN6 has him stand again */
#define EFFECT_ANIMS 4
#define AGAIN 0xC0           /* a last picture's end where it starts over */
#define PART 5               /* bytes a part's */

size_t mk_put(Out *o, const void *data, size_t n) {
	size_t at = o->n;
	if (o->full || n > o->room - o->n) { o->full = true; return 0; }
	memcpy(o->b + at, data, n);
	o->n += n;
	return at;
}

void mk_align(Out *o) {
	static const uint8_t none[4];
	if (o->n & 3) mk_put(o, none, 4 - (o->n & 3));
}

/* ---- the colours ---- */

static uint16_t bgr(const uint8_t *p) { return (uint16_t)(p[0] >> 3 | (p[1] >> 3) << 5 | (p[2] >> 3) << 10); }
static int word(const Colour *c) { return c->r | c->g << 5 | c->b << 10; }

static int colour_at(Colours *cs, uint16_t c, bool make) {
	for (int i = 0; i < cs->n; ++i) if (word(&cs->c[i]) == c) return i;
	if (!make || cs->n == COLOURS_MOST) return -1;
	cs->c[cs->n] = (Colour){ c & 31, c >> 5 & 31, c >> 10 & 31, 0, cs->n };
	return cs->n++;
}

static double joining(const Colour *a, const Colour *b) {
	double r = a->r - b->r, g = a->g - b->g, l = a->b - b->b;
	return (3 * r * r + 4 * g * g + 2 * l * l) * ((double)a->n * (double)b->n / (double)(a->n + b->n));
}

/* the colours the pictures use cut to `keep`, each one's ink in .to */
void mk_reduce(Colours *cs, int keep) {
	int left = cs->n;
	while (left > keep) {
		double least = 1e30;
		int a = -1, b = -1;
		for (int i = 0; i < cs->n; ++i)
			for (int j = i + 1; j < cs->n && cs->c[i].to == i; ++j) {
				if (cs->c[j].to != j) continue;
				double d = joining(&cs->c[i], &cs->c[j]);
				if (d < least) { least = d; a = i; b = j; }
			}
		if (a < 0) break;
		/* (the more used of the two stays as it is drawn) */
		if (cs->c[a].n < cs->c[b].n) { int t = a; a = b; b = t; }
		cs->c[a].n += cs->c[b].n;
		cs->c[b].to = a;
		--left;
	}
	int ink[COLOURS_MOST], n = 1;
	memset(ink, 0, sizeof ink);
	for (int i = 0; i < cs->n; ++i)
		if (cs->c[i].to == i) { cs->ink[n] = (uint16_t)word(&cs->c[i]); ink[i] = n++; }
	for (int i = 0; i < cs->n; ++i) {
		int r = i;
		while (cs->c[r].to != r) r = cs->c[r].to;
		cs->c[i].b |= ink[r] << 8;   /* (its ink kept over its blue: .to still leads others on) */
	}
	for (int i = 0; i < cs->n; ++i) { cs->c[i].to = cs->c[i].b >> 8; cs->c[i].b &= 31; }
}

void crossmod_window(const uint8_t *rgba, int w, int h, int x, int y, int cw, int ch, int inks, uint8_t *out, uint16_t pal[16]) {
	Colours *cs = calloc(1, sizeof *cs);
	memset(out, 0, (size_t)cw * (size_t)ch);
	memset(pal, 0, 16 * sizeof *pal);
	for (int pass = 0; cs && pass < 2; ++pass) {
		for (int j = 0; j < ch; ++j)
			for (int i = 0; i < cw; ++i) {
				int px = x + i, py = y + j;
				const uint8_t *p = px >= 0 && py >= 0 && px < w && py < h ? rgba + 4 * ((size_t)py * (size_t)w + (size_t)px) : NULL;
				int c = p && p[3] >= 128 ? colour_at(cs, bgr(p), !pass) : -1;
				if (c >= 0 && !pass) ++cs->c[c].n;
				else if (c >= 0) out[j * cw + i] = (uint8_t)cs->c[c].to;
			}
		if (!pass) mk_reduce(cs, inks);
	}
	if (cs) memcpy(pal, cs->ink, 16 * sizeof *pal);
	free(cs);
}

/* ---- a picture ---- */

typedef uint8_t Box[BOX_H][BOX_W];
#define SHADE_UP 8           /* how far over his feet a shadow in his pictures goes, */
#define SHADE_RUN 5          /* ... its least width where his boots have its colour too, */
#define SHADE_WIDE 6         /* ... and its first row's, */
#define SHADE_LEAST 20       /* ... and the least of it that is one */
#define SHADE_LIGHT 8        /* ... as light as it may be, of 31 */

/* MegaMan's shadow's shape, a slant ellipse at his feet: half as wide as `half` */
static void shadow(Box box, int half, uint8_t ink) {
	for (int y = -3; y <= 3; ++y)
		for (int x = -half; x <= half; ++x) {
			int slant = x / 8;
			long d = (long)x * x * 9 + (long)(y + slant) * (y + slant) * half * half;
			if (d <= 9L * half * half) box[FEET_Y + y][FEET_X + x] = ink;
		}
}

/* picture `f` with its point (ox, oy) on (`at_x`, `at_y`) of the box */
static void paint_at(Making *k, const CrossmodFrame *f, int at_x, int at_y, bool flip, Box box, Box under) {
	const Crossmod *m = k->m;
	Colours *cs = &k->cs;
	for (int y = 0; y < f->h; ++y)
		for (int x = 0; x < f->w; ++x) {
			const uint8_t *p = m->sheet + 4 * ((size_t)(f->y + y) * (size_t)m->w + (size_t)(f->x + x));
			int bx = at_x + (flip ? f->ox - x : x - f->ox), by = at_y + y - f->oy;
			if (p[3] < 128 || bx < 0 || by < 0 || bx >= BOX_W || by >= BOX_H) continue;
			int c = colour_at(cs, bgr(p), false);
			if (c < 0) continue;
			box[by][bx] = (uint8_t)cs->c[c].to;
			under[by][bx] = bgr(p) == k->shade && by >= FEET_Y + k->shade_top;
		}
}

/* The shadow out of his picture and into `under`, where paint_at marked its colour: his own, or MegaMan's where the
 * picture has none */
static void shadow_out(const Making *k, Box box, Box under) {
	int n = 0;
	for (int y = 0; y < BOX_H; ++y)
		for (int x = 0, to; x < BOX_W; x = to) {
			for (to = x + 1; to < BOX_W && !under[y][to] == !under[y][x]; ++to) { }
			const bool is = under[y][x] && to - x >= k->shade_run;
			n += is ? to - x : 0;
			for (int i = x; i < to; ++i) {
				under[y][i] = is ? box[y][i] : 0;
				if (is) box[y][i] = 0;
			}
		}
	if (n >= SHADE_LEAST) return;
	for (int y = 0; n && y < BOX_H; ++y) for (int x = 0; x < BOX_W; ++x) if (under[y][x]) box[y][x] = under[y][x];
	memset(under, 0, sizeof(Box));
	shadow(under, 15, k->dark);
}

/* (his buster over him: BN6's MegaMan has his in every picture he shoots in, and a weapon's goes over it) */
static void paint(Making *k, const CrossmodFrame *f, Box box, Box under) {
	const Crossmod *m = k->m;
	memset(box, 0, sizeof(Box));
	memset(under, 0, sizeof(Box));
	if (!f) return;
	const CrossmodFrame *arm = crossmod_arm(m, f);
	const CrossmodFrame *cape = crossmod_worn(m, f);
	paint_at(k, f, FEET_X, FEET_Y, f->flip, box, under);
	if (cape) paint_at(k, cape, FEET_X, FEET_Y, f->flip != cape->flip, box, under);
	/* (a point is where it is once the picture is turned, and his arm turned by itself alone: FlashMan's, Kunoichi's) */
	if (arm) paint_at(k, arm, FEET_X + f->bx - f->ox, FEET_Y + f->by - f->oy, arm->flip, box, under);
}

static bool inked(Box box, int tx, int ty) {
	for (int y = 0; y < 8; ++y)
		for (int x = 0; x < 8; ++x)
			if (box[ty * 8 + y][tx * 8 + x]) return true;
	return false;
}

/* An object's shapes, the largest first: tiles across and down, its size and shape bits */
static const struct { uint8_t w, h, size, shape; } shapes[] = {
	{ 8, 8, 3, 0 }, { 8, 4, 3, 1 }, { 4, 8, 3, 2 }, { 4, 4, 2, 0 }, { 4, 2, 2, 1 }, { 2, 4, 2, 2 },
	{ 2, 2, 1, 0 }, { 4, 1, 1, 1 }, { 1, 4, 1, 2 }, { 2, 1, 0, 1 }, { 1, 2, 0, 2 }, { 1, 1, 0, 0 },
};
#define SHAPES ((int)(sizeof shapes / sizeof *shapes))
#define GRID_W (BOX_W / 8)
#define GRID_H (BOX_H / 8)

/* the picture cut into objects over its inked tiles, a shape taken where all but an eighth of it is inked: its tiles
 * into `tiles` (their count returned, -1 past a sprite's), its parts into `parts` with the two bytes that end them */
static int cut(Box box, uint8_t *tiles, uint8_t *parts, int *nparts) {
	bool left[GRID_H][GRID_W];
	int n = 0;
	*nparts = 0;
	/* (the grid placed so that its lines meet his feet) */
	for (int y = 0; y < GRID_H; ++y) for (int x = 0; x < GRID_W; ++x) left[y][x] = inked(box, x, y);
	for (int s = 0; s < SHAPES; ++s)
		for (int y = 0; y + shapes[s].h <= GRID_H; ++y)
			for (int x = 0; x + shapes[s].w <= GRID_W; ++x) {
				int w = shapes[s].w, h = shapes[s].h, have = 0;
				for (int j = 0; j < h; ++j) for (int i = 0; i < w; ++i) have += left[y + j][x + i];
				if (have * 8 < w * h * 7) continue;
				if (n + w * h > TILES_MOST || *nparts == PARTS_MOST) return -1;
				uint8_t *p = parts + PART * (*nparts)++;
				p[0] = (uint8_t)n;
				p[1] = (uint8_t)(x * 8 - FEET_X);
				p[2] = (uint8_t)(y * 8 - FEET_Y);
				p[3] = shapes[s].size;
				p[4] = shapes[s].shape;
				for (int j = 0; j < h; ++j)
					for (int i = 0; i < w; ++i, ++n) {
						left[y + j][x + i] = false;
						for (int b = 0; b < 32; ++b) {
							int px = (x + i) * 8 + b % 4 * 2, py = (y + j) * 8 + b / 4;
							tiles[n * 32 + b] = (uint8_t)(box[py][px] | box[py][px + 1] << 4);
						}
					}
			}
	memset(parts + PART * *nparts, 0xFF, PART);
	return n;
}

/* The shadow as one part before his `*np`, which `n` tiles are for: the tiles then, 0 where there is no room. What
 * shares his depth, a barrier round him, BN6 puts over his first part and under the rest: MegaMan's is his shadow. With
 * none it is a clear tile, so that no body goes under */
static int shadow_part(Box under, uint8_t *tiles, int n, uint8_t *parts, int *np) {
	int x0 = BOX_W, x1 = -1, y0 = BOX_H, y1 = -1, s = SHAPES - 1;
	for (int y = 0; y < BOX_H; ++y)
		for (int x = 0; x < BOX_W; ++x) {
			if (!under[y][x]) continue;
			if (x < x0) x0 = x;
			if (x > x1) x1 = x;
			if (y < y0) y0 = y;
			y1 = y;
		}
	if (x1 < 0) { x0 = x1 = FEET_X; y0 = y1 = FEET_Y; }
	while (s >= 0 && (shapes[s].w * 8 <= x1 - x0 || shapes[s].h * 8 <= y1 - y0)) --s;
	if (s < 0 || n + shapes[s].w * shapes[s].h > TILES_MOST || *np == PARTS_MOST || x0 + 64 > BOX_W || y0 + 64 > BOX_H + 48) return 0;
	memmove(parts + PART, parts, PART * (size_t)(++*np));
	memcpy(parts, (uint8_t[PART]){ (uint8_t)n, (uint8_t)(x0 - FEET_X), (uint8_t)(y0 - FEET_Y), shapes[s].size, shapes[s].shape }, PART);
	for (int j = 0; j < shapes[s].h; ++j)
		for (int i = 0; i < shapes[s].w; ++i, ++n)
			for (int b = 0; b < 32; ++b) {
				int px = x0 + i * 8 + b % 4 * 2, py = y0 + j * 8 + b / 4;
				tiles[n * 32 + b] = py < BOX_H && px + 1 < BOX_W ? (uint8_t)(under[py][px] | under[py][px + 1] << 4) : 0;
			}
	return n;
}

/* ---- the animations ---- */

/* Which of the mod's states each of MegaMan's animations shows, and which part of it, in eighths: Gregar's 24, and those of
 * the hacks' MegaMan, whose first sixteen are the same and who has 41 (looked at one by one, docs/rom/custom-crosses.md) */
typedef struct { const char *state; uint8_t from, to; } Shown;
#define BOTH { "IDLE", 0, 0 }, { "HIT", 0, 8 }, { "HIT", 0, 0 }, { "MOVE", 4, 8 }, { "MOVE", 0, 4 }, { "SWING_HILT", 0, 8 }, \
	{ "THROW", 0, 8 }, { "IDLE", 0, 0 }, { "SHOOT", 0, 8 }, { "SHOOT", 0, 8 }, { "SHOOT", 0, 0 }, { "SHOOT", 0, 8 }, \
	{ "SWING_HAND", 0, 8 }, { "SHOOT", 0, 8 }, { "SHOOT", 0, 8 }, { "IDLE", 0, 0 }, { "SHOOT", 0, 8 }, { "IDLE", 0, 0 }
static const Shown gregars[] = {
	BOTH, { "SWING_HAND", 0, 0 }, { "SWING_HAND", 0, 8 }, { "IDLE", 0, 0 }, { NULL, 0, 0 }, { NULL, 0, 0 }, { NULL, 0, 0 },
};
static const Shown hacks[] = {
	BOTH, { "SHOOT", 0, 8 }, { "SHOOT", 0, 0 }, { "HIT", 0, 0 }, { "SWING_HAND", 0, 8 }, { "SHOOT", 0, 0 }, { "SHOOT", 0, 0 },
	{ "SHOOT", 0, 0 }, { "SHOOT", 0, 8 }, { "SHOOT", 0, 0 }, { "SHOOT", 0, 8 }, { "SHOOT", 0, 0 }, { "SHOOT", 0, 8 }, { "SHOOT", 0, 8 },
	{ "SHOOT", 0, 0 }, { "SHOOT", 0, 0 }, { "SHOOT", 0, 8 }, { "SHOOT", 0, 0 }, { "SWING_HAND", 0, 8 }, { "HIT", 0, 8 }, { "SWING_HILT", 0, 8 },
	{ "SWING_HAND", 0, 8 }, { "IDLE", 0, 0 }, { "HIT", 0, 8 },
};
#define GREGARS ((int)(sizeof gregars / sizeof *gregars))
#define HACKS   ((int)(sizeof hacks / sizeof *hacks))
/* As many as he is made with, whichever MegaMan he stands in for: a hack's attacks play over the cartridge's pictures
 * too, and one past what the base has is a pose held */
#define ANIMS 64

static Shown shown_as(int anim, int base_anims) {
	static const Shown stood = { "IDLE", 0, 0 };
	if (base_anims <= GREGARS && anim < GREGARS) return gregars[anim];
	return anim < HACKS ? hacks[anim] : stood;
}

static const char *const slashes[] = { "ZCS", "CHARGE_SLASH", "CHARGED_SLASH", "Z-SABER_3", "SABER_3", "SABER", "SWORD", "SLASH", "SWING_HAND" };

static const CrossmodState *slash_state(const Crossmod *m) {
	for (size_t i = 0; i < sizeof slashes / sizeof *slashes; ++i) {
		const CrossmodState *s = crossmod_state(m, slashes[i]);
		if (s) return s;
	}
	return NULL;
}

/* the picture of `s` that shows `at` of `whole` into its part [from, to) in eighths */
const CrossmodFrame *mk_when(const Crossmod *m, const CrossmodState *s, int from, int to, int at, int whole) {
	int all = 0, t;
	for (int i = 0; i < s->n; ++i) all += m->frames[s->first + i].time;
	t = to > from && whole ? all * from / 8 + all * (to - from) * at / (8 * whole) : 0;
	for (int i = 0; i < s->n; ++i) {
		t -= m->frames[s->first + i].time;
		if (t < 0 || i == s->n - 1) return &m->frames[s->first + i];
	}
	return NULL;
}

static const CrossmodState *state_or_idle(const Crossmod *m, const char *name) {
	const CrossmodState *s = crossmod_state(m, name);
	if (!s && !strcmp(name, "SWING_HAND")) s = crossmod_state(m, "SWING_HILT");
	if (!s && !strcmp(name, "SWING_HILT")) s = crossmod_state(m, "SWING_HAND");
	return s ? s : crossmod_state(m, "IDLE");
}

/* the first of the pictures made that is `f` again, in another state or for another time; itself where none is */
static const CrossmodFrame *made_as(const Making *k, const CrossmodFrame *f) {
	CrossmodFrame want = *f;
	for (int i = 0; i < k->m->nframes; ++i) {
		if (!k->tiles[i]) continue;
		want.time = k->m->frames[i].time;
		if (!memcmp(&want, &k->m->frames[i], sizeof want) && !f->armed) return &k->m->frames[i];
	}
	return f;
}

bool mk_picture(Making *k, const CrossmodFrame *f, uint32_t *tiles, uint32_t *parts) {
	static Box box, under;
	static uint8_t t[TILES_MOST * 32];
	uint8_t p[PART * (PARTS_MOST + 1)], len[4];
	if (f) f = made_as(k, f);
	int i = f ? (int)(f - k->m->frames) : CROSSMOD_FRAMES, np;
	if (!k->tiles[i]) {
		paint(k, f, box, under);
		if (k->dark) shadow_out(k, box, under);
		int n = cut(box, t, p, &np), all = k->dark && n >= 0 ? shadow_part(under, t, n, p, &np) : 0;
		if (!all && k->dark) {
			/* (too large to have it apart) */
			for (int y = 0; y < BOX_H; ++y) for (int x = 0; x < BOX_W; ++x) if (!box[y][x]) box[y][x] = under[y][x];
			n = cut(box, t, p, &np);
		} else if (all) n = all;
		if (n < 0) return false;
		/* (nothing in it: BN6's own such picture is one clear tile) */
		if (!n) {
			memset(t, 0, 32);
			memcpy(p, (uint8_t[2 * PART]){ 0, 0, 0xF8, 0, 0, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF }, 2 * PART);
			n = np = 1;
		}
		if (n > k->most) k->most = n;
		put32(len, (uint32_t)n * 32);
		mk_align(&k->out);
		k->tiles[i] = (uint32_t)mk_put(&k->out, len, 4);
		mk_put(&k->out, t, (size_t)n * 32);
		put32(len, 4);
		k->parts[i] = (uint32_t)mk_put(&k->out, len, 4);
		mk_put(&k->out, p, PART * (size_t)(np + 1));
	}
	*tiles = k->tiles[i];
	*parts = k->parts[i];
	return !k->out.full;
}

/* an animation of the base's: its pictures' count, 0 where it has none such (a hack's list runs on into other bytes),
 * and the time before picture `upto` */
int mk_base_frames(const uint8_t *base, size_t size, int anim, int upto, int *before, uint8_t rec[PICTURE]) {
	size_t at = 4 + (size_t)get32(base + 4 + 4 * anim);
	int n = 0;
	*before = 0;
	for (; at < size && size - at >= PICTURE && n < 32; at += PICTURE, ++n) {
		/* (a flag of 1 or 2 is a cue an attack waits for) */
		if (!base[at + 16] || base[at + 17] || (base[at + 18] & 0x3C) || base[at + 19] || get32(base + at) >= size) return 0;
		if (n == upto) memcpy(rec, base + at, PICTURE);
		else if (n < upto || upto < 0) *before += base[at + 16];
		if (base[at + 18] & LAST) return n + 1;
	}
	return 0;
}

/* A swing of his keeps step with MegaMan's: with as many of his pictures left as the base has to come after its `i`-th
 * of `n` in animation `anim`, so that it ends on the last, his arm raised, whatever times the mod gives them (the
 * hacks wind up with more of them) */
static const CrossmodFrame *in_step(const Crossmod *m, const CrossmodState *s, Shown as, const CrossmodFrame *f, const uint8_t *base, int anim, int i, int n) {
	if (!base || as.to <= as.from || !strstr(as.state, "SWING_")) return f;
	const size_t at = 4 + (size_t)get32(base + 4 + 4 * anim);
	int left = 0;
	for (int k = i + 1; k < n; ++k) left += get32(base + at + PICTURE * (size_t)k) != get32(base + at + PICTURE * (size_t)(k - 1));
	const CrossmodFrame *by_left = &m->frames[s->first + (left < s->n ? s->n - 1 - left : 0)];
	return by_left > f ? by_left : f;
}

/* how many the base has, up to the first that is none */
static int base_count(const uint8_t *base, size_t size) {
	int listed = size > 8 ? (int)(get32(base + 4) / 4) : 0, n = 0, before;
	uint8_t rec[PICTURE];
	while (n < listed && n < ANIMS && mk_base_frames(base, size, n, -1, &before, rec)) ++n;
	return n;
}

static void picture_count(Making *k, const CrossmodFrame *f) {
	for (int y = 0; f && y < f->h; ++y)
		for (int x = 0; x < f->w; ++x) {
			const uint8_t *p = k->m->sheet + 4 * ((size_t)(f->y + y) * (size_t)k->m->w + (size_t)(f->x + x));
			int c = p[3] < 128 ? -1 : colour_at(&k->cs, bgr(p), true);
			if (c >= 0) ++k->cs.c[c].n;
		}
}

void mk_colours(Making *k, const CrossmodState *s) {
	for (int i = 0; s && i < s->n; ++i) {
		picture_count(k, &k->m->frames[s->first + i]);
		picture_count(k, crossmod_arm(k->m, &k->m->frames[s->first + i]));
		picture_count(k, crossmod_worn(k->m, &k->m->frames[s->first + i]));
	}
}

static uint8_t darkest(const Colours *cs) {
	int best = 1;
	long least = LONG_MAX;
	for (int i = 1; i <= INKS; ++i) {
		long l = 3 * (cs->ink[i] & 31) + 6 * (cs->ink[i] >> 5 & 31) + (cs->ink[i] >> 10 & 31);
		if (l < least && (i == 1 || cs->ink[i])) { least = l; best = i; }
	}
	return (uint8_t)best;
}

/* the picture's pixel as a colour, -1 clear */
static int colour_in(const Crossmod *m, const CrossmodFrame *f, int x, int y) {
	const uint8_t *p = m->sheet + 4 * ((size_t)(f->y + y) * (size_t)m->w + (size_t)(f->x + x));
	return p[3] < 128 ? -1 : bgr(p);
}

/* The shadow drawn in his pictures: a dark colour, the most of what is at his feet as he stands. One nothing else of him
 * has is the shadow wherever it is there; else it is where it lies side by side, from the first row that is wide */
static void shade_find(Making *k) {
	const CrossmodState *s = crossmod_state(k->m, "IDLE");
	const CrossmodFrame *f = s && s->n ? &k->m->frames[s->first] : NULL;
	Colours *cs = f ? calloc(1, sizeof *cs) : NULL;
	k->shade = -1;
	if (!cs) return;
	const int top = f->oy > SHADE_UP ? f->oy - SHADE_UP : 0;
	int best = -1, all = 0, c;
	for (int y = top; y < f->h; ++y)
		for (int x = 0; x < f->w; ++x)
			if ((c = colour_in(k->m, f, x, y)) >= 0 && (c = colour_at(cs, (uint16_t)c, true)) >= 0 && ++cs->c[c].n > (best < 0 ? 0 : cs->c[best].n)) best = c;
	const Colour is = best < 0 ? (Colour){ 0 } : cs->c[best];
	free(cs);
	if (is.n < 2 * SHADE_LEAST || is.r >= SHADE_LIGHT || is.g >= SHADE_LIGHT || is.b >= SHADE_LIGHT) return;
	k->shade = word(&is);
	k->shade_top = top - f->oy;
	k->shade_run = 1;
	for (int y = 0; y < f->h; ++y) for (int x = 0; x < f->w; ++x) all += colour_in(k->m, f, x, y) == k->shade;
	if (all == is.n) return;
	k->shade_run = SHADE_RUN;
	for (int y = top; y < f->h; ++y)
		for (int x = 0, run = 0; x < f->w; ++x)
			if ((run = colour_in(k->m, f, x, y) == k->shade ? run + 1 : 0) == SHADE_WIDE) { k->shade_top = y - f->oy; return; }
}

/* a record's times and end for a picture the base has none for */
static void record_plain(uint8_t rec[PICTURE], int time, bool last) {
	memset(rec, 0, PICTURE);
	rec[16] = (uint8_t)(time < 1 ? 1 : time);
	rec[18] = last ? LAST : 0;
}

/* a colour `of` its 31 paled, or as Full Synchro has it, as MegaMan's own are (an outline stays) */
static uint16_t shade(uint16_t c, int which) {
	int v[3] = { c & 31, c >> 5 & 31, c >> 10 & 31 }, grey = (v[0] + v[1] + v[2]) / 3;
	for (int i = 0; i < 3 && grey > 3; ++i) {
		if (which == SYNCHRO) v[i] += (31 - v[i]) / 4;
		else { v[i] = (v[i] + grey) / 2; v[i] += (31 - v[i]) / 4; }
	}
	return (uint16_t)(v[0] | v[1] << 5 | v[2] << 10);
}

uint32_t mk_ends(Making *k, uint32_t *step) {
	/* (a picture's part has no steps of its own: BN6's bytes for one that stays) */
	static const uint8_t steps[12] = { 4, 0, 0, 0, 0, 1, 0x80, 0xFF, 0xFF, 0xFF, 0, 0 };
	uint8_t pal[4 + 32 * (PALETTES + CROSSMOD_TINTS)] = { 0x20 };
	const int all = PALETTES + k->tints;
	for (int p = 0; p < all; ++p)
		for (int i = 1; i <= INKS; ++i) put16(pal + 4 + 32 * p + 2 * i, p == PALE || p == SYNCHRO ? shade(k->cs.ink[i], p) : k->cs.ink[i]);
	uint32_t at = (uint32_t)mk_put(&k->out, pal, 4 + 32 * (size_t)all);
	*step = (uint32_t)mk_put(&k->out, steps, sizeof steps);
	return at;
}

/* the animations past MegaMan's: the mod's `s`, in at most `most` frames */
typedef struct { const CrossmodState *s; int most; bool again; } Added;

static int state_time(const Crossmod *m, const CrossmodState *s, int n) {
	int t = 0;
	for (int i = 0; i < n && i < s->n; ++i) t += m->frames[s->first + i].time;
	return t;
}

/* where a sprite's records go as they are made, and its palettes and its steps, which each of them names */
typedef struct { uint32_t at, pals, step; } Records;

/* the sprite's head and its `n` animations' places, of `counts` pictures each, then the palettes */
static bool begin(Making *k, const int *counts, int n, Records *r) {
	size_t total = 0;
	uint8_t w[4];
	mk_put(&k->out, (uint8_t[4]){ 0, 0, 1, (uint8_t)n }, 4);
	uint32_t at = 4u * (uint32_t)n;
	r->at = 4 + at;
	for (int a = 0; a < n; ++a) {
		put32(w, at);
		mk_put(&k->out, w, 4);
		at += PICTURE * (uint32_t)counts[a];
		total += PICTURE * (size_t)counts[a];
	}
	if (k->out.full || k->out.room - k->out.n < total) return false;
	k->out.n += total;
	r->pals = mk_ends(k, &r->step);
	return true;
}

/* the next record `rec`, its picture `f` (NULL a clear one) */
static bool picture_in(Making *k, Records *r, uint8_t *rec, const CrossmodFrame *f) {
	uint32_t tiles, parts;
	if (!mk_picture(k, f, &tiles, &parts)) return false;
	put32(rec, tiles - 4);
	put32(rec + 4, r->pals - 4);
	put32(rec + 8, r->step - 4);
	put32(rec + 12, parts - 4);
	memcpy(k->out.b + r->at, rec, PICTURE);
	r->at += PICTURE;
	return true;
}

/* an animation as the mod has it, squeezed to its most; with no state one clear picture */
static bool animation_in(Making *k, Records *r, const Added *own) {
	const int n = own->s ? own->s->n : 1, time = own->s ? state_time(k->m, own->s, n) : 0;
	uint8_t rec[PICTURE];
	for (int i = 0; i < n; ++i) {
		const CrossmodFrame *f = own->s ? &k->m->frames[own->s->first + i] : NULL;
		record_plain(rec, !f ? 8 : time > own->most ? f->time * own->most / time : f->time, i == n - 1);
		if (own->again && i == n - 1) rec[18] = AGAIN;
		if (!picture_in(k, r, rec, f)) return false;
	}
	return true;
}

static bool make(Making *k, const uint8_t *base, size_t base_size, int have, const Added *added, int nadded) {
	int counts[ANIMS + ADDED], before;
	uint8_t rec[PICTURE];
	Records r;
	for (int a = 0; a < ANIMS; ++a) counts[a] = a < have ? mk_base_frames(base, base_size, a, -1, &before, rec) : 1;
	for (int a = 0; a < nadded; ++a) counts[ANIMS + a] = added[a].s->n;
	if (!begin(k, counts, ANIMS + nadded, &r)) return false;
	for (int a = 0; a < ANIMS; ++a) {
		const bool base_has = a < have;
		const Shown as = shown_as(a, have);
		const CrossmodState *s = as.state ? state_or_idle(k->m, as.state) : NULL;
		int whole = 0;
		if (base_has) (void)mk_base_frames(base, base_size, a, -1, &whole, rec);
		for (int i = 0; i < counts[a]; ++i) {
			before = 0;
			if (base_has) (void)mk_base_frames(base, base_size, a, i, &before, rec);
			else record_plain(rec, 8, true);
			const CrossmodFrame *f = s ? in_step(k->m, s, as, mk_when(k->m, s, as.from, as.to, before, whole), base_has ? base : NULL, a, i, counts[a]) : NULL;
			if (!picture_in(k, &r, rec, f)) return false;
		}
	}
	for (int a = 0; a < nadded; ++a) if (!animation_in(k, &r, &added[a])) return false;
	k->out.b[0] = (uint8_t)k->most;
	return !k->out.full;
}

_Static_assert(PALETTES == CROSSMOD_TINTS_FROM, "the Crosses' palettes after MegaMan's first");
size_t crossmod_palettes(const CrossmodSprite *s) {
	size_t first = 4 + (size_t)get32(s->data + 4);
	return 8 + (size_t)get32(s->data + first + 4);
}

const CrossmodState *crossmod_move(const Crossmod *m, int move) {
	const CrossmodStrike *strike = move >= CROSSMOD_MOVE_STRIKE && !m->nboss ? crossmod_strike(m->charged) : NULL;
	if (move >= CROSSMOD_MOVE_BOSS) {
		strike = move - CROSSMOD_MOVE_BOSS < (m->nboss ? m->nboss : CROSSMOD_ONS) ? crossmod_strike((CrossmodCharged)m->boss[move - CROSSMOD_MOVE_BOSS]) : NULL;
		return strike && strike->pose ? crossmod_state(m, strike->pose) : NULL;
	}
	if (move >= CROSSMOD_MOVE_STRIKE) {
		const char *name = !strike ? NULL : move == CROSSMOD_MOVE_STRIKE ? strike->pose : strike->held;
		return name ? crossmod_state(m, name) : NULL;
	}
	static const char *const names[CROSSMOD_MOVE_STRIKE] = { "BUSTER", "CBUSTER", "Z-SABER_1", "Z-SABER_2", "Z-SABER_3", "SHIELD_START", "SHIELD_LOOP", "SHIELD_END", "SHIELD_THROW" };
	const CrossmodState *s = crossmod_state(m, names[move]);
	/* (an arm alone has the gun's name without his before it) */
	return s && (move >= CROSSMOD_MOVE_SABER || strcmp(s->name, names[move])) ? s : NULL;
}

bool crossmod_combo(const Crossmod *m) {
	for (int i = 0; i < 3; ++i) if (!crossmod_move(m, CROSSMOD_MOVE_SABER + i)) return false;
	return m->kind == CROSSMOD_SWORD;
}

bool crossmod_shields(const Crossmod *m) {
	for (int i = CROSSMOD_MOVE_SHIELD; i <= CROSSMOD_MOVE_SHIELD_THROWN; ++i) if (!crossmod_move(m, i)) return false;
	return crossmod_state(m, "BOOMERANG") != NULL;
}

/* his move as it plays: the picture it strikes with, and the one a next may follow from, as the mod's own script has them */
static CrossmodMove move_timed(const Crossmod *m, int move, const CrossmodState *s, int anim) {
	static const uint8_t hits[CROSSMOD_MOVES] = { [CROSSMOD_MOVE_SABER] = 1, 0, 2, [CROSSMOD_MOVE_SHIELD_LOWERED] = 4, 3 };
	static const uint8_t nexts[CROSSMOD_MOVES] = { [CROSSMOD_MOVE_SABER] = 5, 4, 7 };
	return (CrossmodMove){ (int16_t)anim, (uint8_t)state_time(m, s, s->n), (uint8_t)state_time(m, s, hits[move]), (uint8_t)state_time(m, s, nexts[move]) };
}

bool crossmod_sprite(const Crossmod *m, const uint8_t *base, size_t base_size, size_t most, CrossmodSprite *out) {
	const int have = base_count(base, base_size);
	if (have <= CROSSMOD_SLASH_FOR) return false;
	const CrossmodState *slash = m->kind == CROSSMOD_SWORD ? slash_state(m) : NULL;
	Making *k = calloc(1, sizeof *k);
	if (!k) return false;
	Added added[ADDED];
	CrossmodMove moves[CROSSMOD_MOVES];
	int nadded = 0;
	if (slash) added[nadded++] = (Added){ slash, SLASH_TIME, false };
	const CrossmodStrike *strike = crossmod_strike(m->charged);
	CrossmodState pose;
	const bool shields = crossmod_shields(m), combo = crossmod_combo(m);
	for (int i = 0; i < CROSSMOD_MOVES; ++i) {
		const bool has = i < CROSSMOD_MOVE_SABER || i >= CROSSMOD_MOVE_STRIKE || (i < CROSSMOD_MOVE_SHIELD ? combo : shields);
		const CrossmodState *s = has ? crossmod_move(m, i) : NULL;
		moves[i] = (CrossmodMove){ .anim = -1 };
		if (s && i == CROSSMOD_MOVE_STRIKE && strike && strike->pictures && strike->pictures < s->n) {   /* (as far as an object of BN6's reaches) */
			pose = *s;
			pose.n = strike->pictures;
			s = &pose;
		}
		if (!s || state_time(m, s, s->n) > MOVE_MOST) continue;
		moves[i] = move_timed(m, i, s, ANIMS + nadded);
		added[nadded++] = (Added){ s, MOVE_MOST, i == CROSSMOD_MOVE_SHIELD_HELD || i == CROSSMOD_MOVE_STRIKE_HELD };
	}
	k->m = m;
	k->tints = CROSSMOD_TINTS;
	k->out = (Out){ malloc(most), 0, most, false };
	bool ok = k->out.b != NULL;
	if (ok) {
		for (int a = 0; a < ANIMS; ++a) {
			const Shown as = shown_as(a, have);
			if (as.state) mk_colours(k, state_or_idle(m, as.state));
		}
		for (int i = 0; i < nadded; ++i) mk_colours(k, added[i].s);
		mk_reduce(&k->cs, INKS);
		k->dark = darkest(&k->cs);
		shade_find(k);
		ok = make(k, base, base_size, have, added, nadded);
	}
	if (ok) {
		*out = (CrossmodSprite){ k->out.b, k->out.n, slash ? ANIMS : -1, k->most, { { 0 } } };
		memcpy(out->moves, moves, sizeof moves);
	}
	else free(k->out.b);
	free(k);
	return ok;
}

/* the effect's animations `s` of `k`'s own mod */
static bool effect_made(Making *k, const Added *s, int n) {
	int counts[EFFECT_ANIMS] = { 0 };
	Records r;
	for (int a = 0; a < n; ++a) {
		mk_colours(k, s[a].s);
		counts[a] = s[a].s ? s[a].s->n : 1;
	}
	mk_reduce(&k->cs, INKS);
	if (!begin(k, counts, n, &r)) return false;
	for (int a = 0; a < n; ++a) if (!animation_in(k, &r, &s[a])) return false;
	k->out.b[0] = (uint8_t)k->most;
	return !k->out.full;
}

/* `s` over again in `m` past its frames till it lasts `time`: what stands in the air goes as its pictures have ended, though they begin again */
static void repeated(Crossmod *m, CrossmodState *s, int time) {
	const CrossmodState was = *s;
	const int once = state_time(m, &was, was.n);
	if (once <= 0 || once >= time) return;
	s->first = m->nframes;
	s->n = 0;
	for (int t = 0; t < time; t += once)
		for (int i = 0; i < was.n && m->nframes < CROSSMOD_FRAMES; ++i, ++s->n) m->frames[m->nframes++] = m->frames[was.first + i];
}

bool crossmod_effect(const Crossmod *m, const char *const *states, int n, int up, int stays_for, size_t most, CrossmodSprite *out) {
	Added s[EFFECT_ANIMS];
	if (n > EFFECT_ANIMS) return false;
	for (int a = 0; a < n; ++a) {
		s[a] = (Added){ states[a] ? crossmod_thing(m, states[a]) : NULL, INT16_MAX, true };
		if (states[a] && !s[a].s) return false;
	}
	Making *k = calloc(1, sizeof *k);
	Crossmod *raised = malloc(sizeof *raised);
	bool ok = k && raised;
	if (ok) {
		*raised = *m;
		for (int i = 0; n > 1 && s[1].s && i < s[1].s->n; ++i) raised->frames[s[1].s->first + i].oy += (int16_t)up;
		/* (the last of them, where it is asked to: what stays, or an encounter's as it flies) */
		CrossmodState stays = s[n > 2 ? 2 : n - 1].s ? *s[n > 2 ? 2 : n - 1].s : (CrossmodState){ .n = 0 };
		if (stays.n && stays_for) {
			repeated(raised, &stays, stays_for);
			s[n > 2 ? 2 : n - 1].s = &stays;
		}
		k->m = raised;
		k->shade = -1;
		k->out = (Out){ malloc(most), 0, most, false };
		ok = k->out.b && effect_made(k, s, n);
	}
	if (ok) *out = (CrossmodSprite){ k->out.b, k->out.n, -1, k->most, { { 0 } } };
	else if (k) free(k->out.b);
	free(raised);
	free(k);
	return ok;
}
