/* crossmod.h: a mod's character on the net's field and in a chat box, as
 * sprites of BN6's (docs/rom/custom-crosses.md). Both keep what BN6's own
 * MegaMan has there: the field's animations, each as many pictures for as
 * long, and the portrait's steps, by which BN6 blinks and talks. */
#include "crossmod.h"

#include <stdlib.h>
#include <string.h>

#include "bytes.h"
#include "crossmod_make.h"

/* ---- the field ---- */

#define WAYS 8
static const char *const ways[WAYS] = { "U", "UR", "R", "DR", "D", "DL", "L", "UL" };   /* (BN6's order) */
enum { IN = 25, OUT = 33, FIGHT = 41, SPUN = 45, GUARD = 46, AIM = 51, GOT = 24, DOWN = 4 };

static const CrossmodState *drawn(const Crossmod *m, const char *what, int way) {
	char name[32];
	size_t n = strlen(what);
	memcpy(name, what, n);
	name[n] = '_';
	strcpy(name + n + 1, ways[way]);
	return crossmod_state(m, name);
}

/* (one drawn between the grid's ways alone, as Serenade: the nearest of them) */
static const CrossmodState *way_state(const Crossmod *m, const char *what, int way) {
	static const int8_t near[WAYS] = { 1, 1, 3, 3, 3, 5, 5, 7 };
	const CrossmodState *s = drawn(m, what, way);
	return s ? s : drawn(m, what, near[way]);
}

/* his state for what he does `way`, else what comes near it */
static const CrossmodState *doing(const Crossmod *m, const char *what, int way) {
	const CrossmodState *s = way_state(m, what, way);
	if (!s && !strcmp(what, "RUN")) s = way_state(m, "WALK", way);
	if (!s) s = way_state(m, "IDLE", way);
	return s ? s : way_state(m, "IDLE", DOWN);
}

static const CrossmodState *named(const Crossmod *m, const char *const names[], int n) {
	for (int i = 0; i < n; ++i) {
		const CrossmodState *s = crossmod_state(m, names[i]);
		if (s) return s;
	}
	return way_state(m, "IDLE", DOWN);
}

/* The state animation `a` of BN6's MegaMan shows (looked at one by one: he walks, runs, holds up what he got, comes and
 * goes, and the poses of its story's scenes) */
static const CrossmodState *state_of(const Crossmod *m, int a) {
	static const char *const got[] = { "GET", "CHEER" }, *const lying[] = { "DIES", "FAINT" };
	static const int corners[] = { 1, 3, 5, 7 };
	if (a < GOT) return doing(m, a < 8 ? "IDLE" : a < 16 ? "WALK" : "RUN", a % 8);
	if (a == GOT) return named(m, got, 2);
	if (a < FIGHT) return doing(m, "IDLE", (a - IN) % 8);
	if (a < SPUN) return doing(m, "FIGHT", corners[a - FIGHT]);
	if (a >= GUARD && a < GUARD + 4) return doing(m, "GUARD", corners[a - GUARD]);
	if (a >= AIM && a < AIM + 4) return doing(m, "SHOOT", corners[a - AIM]);
	if ((a >= 58 && a <= 62) || a >= 71) return named(m, lying, 2);
	return doing(m, "IDLE", DOWN);
}

/* ... and its picture at the i-th of `n`, `before` of `whole` past: NULL where he is not to be seen, as he comes and goes */
static const CrossmodFrame *shown(const Crossmod *m, int a, int i, int n, int before, int middle, int whole) {
	const CrossmodState *s = state_of(m, a);
	const bool comes = a >= IN && a < OUT, goes = a >= OUT && a < FIGHT;
	if (a == SPUN) {
		if (!i) return NULL;
		s = doing(m, "IDLE", n > 2 ? (DOWN + (i - 1) * WAYS / (n - 2)) % WAYS : DOWN);
	}
	if (!s || (comes && middle * 2 < whole) || (goes && middle * 2 >= whole)) return NULL;
	if (a >= AIM && a < AIM + 4) return &m->frames[s->first];
	/* (what he got is held up in the last of them) */
	if (a == GOT) return &m->frames[s->first + (i + s->n < n ? 0 : i + s->n - n)];
	if (a >= FIGHT && a != SPUN) return &m->frames[s->first + s->n - 1];
	return mk_when(m, s, 0, a < 8 || comes || goes || a == SPUN ? 0 : 8, before, whole);
}

static bool field_make(Making *k, const uint8_t *base, size_t size, int anims) {
	uint8_t head[4] = { 0, 0, 1, (uint8_t)anims }, rec[PICTURE], w[4];
	int total = 0, before, n;
	uint32_t at = 4u * (uint32_t)anims, records = 4 + at, step;
	mk_put(&k->out, head, 4);
	for (int a = 0; a < anims; ++a, at += PICTURE * (uint32_t)n, total += n) {
		n = mk_base_frames(base, size, a, -1, &before, rec);
		if (!n) return false;
		put32(w, at);
		mk_put(&k->out, w, 4);
	}
	if (k->out.full || k->out.room - k->out.n < PICTURE * (size_t)total) return false;
	k->out.n += PICTURE * (size_t)total;
	uint32_t pals = mk_ends(k, &step);
	for (int a = 0; a < anims; ++a) {
		int whole;
		n = mk_base_frames(base, size, a, -1, &whole, rec);
		for (int i = 0; i < n; ++i, records += PICTURE) {
			uint32_t tiles, parts;
			(void)mk_base_frames(base, size, a, i, &before, rec);
			if (!mk_picture(k, shown(k->m, a, i, n, before, before + rec[16] / 2, whole), &tiles, &parts)) return false;
			put32(rec, tiles - 4);
			put32(rec + 4, pals - 4);
			put32(rec + 8, step - 4);
			put32(rec + 12, parts - 4);
			memcpy(k->out.b + records, rec, PICTURE);
		}
	}
	k->out.b[0] = (uint8_t)k->most;
	return !k->out.full;
}

/* `walk` without its run, whose pictures its walk's stand in for */
static Crossmod *walks_alone(const Crossmod *walk) {
	Crossmod *m = malloc(sizeof *m);
	if (!m) return NULL;
	*m = *walk;
	for (int i = 0; i < m->nstates; ++i)
		if (strstr(m->states[i].name, "RUN_")) m->states[i].n = 0;
	return m;
}

static bool field_of(const Crossmod *walk, const uint8_t *base, size_t base_size, size_t most, CrossmodSprite *out) {
	const int anims = base_size > 8 ? (int)(get32(base + 4) / 4) : 0;
	if (anims <= AIM + 4 || anims > 255 || !way_state(walk, "IDLE", DOWN) || !way_state(walk, "WALK", DOWN)) return false;
	Making *k = calloc(1, sizeof *k);
	if (!k) return false;
	k->m = walk;
	k->out = (Out){ malloc(most), 0, most, false };
	bool ok = k->out.b != NULL;
	if (ok) {
		/* (by how long he is seen in them: the walk's are most of what is seen) */
		for (int a = 0; a < GOT; ++a) mk_colours(k, state_of(walk, a));
		mk_reduce(&k->cs, INKS);
		ok = field_make(k, base, base_size, anims);
	}
	if (ok) *out = (CrossmodSprite){ k->out.b, k->out.n, -1, k->most };
	else free(k->out.b);
	free(k);
	return ok;
}

bool crossmod_field(const Crossmod *walk, const uint8_t *base, size_t base_size, size_t most, CrossmodSprite *out) {
	if (field_of(walk, base, base_size, most, out)) return true;
	/* (more pictures than the room holds: PlantMan's walk and run, each way) */
	Crossmod *less = walks_alone(walk);
	bool ok = less && field_of(less, base, base_size, most, out);
	free(less);
	return ok;
}

/* ---- the portrait ---- */

#define MUG_W 40
#define MUG_H 48
#define MUG_TILES 54         /* as many as BN6's largest has */
#define POSES 5              /* still, eyes half shut, shut, mouth open, half open */
typedef struct { uint8_t px[MUG_H][MUG_W]; } Pose;

/* the mod's picture of each, NULL: as it is still */
static void poses_of(const Crossmod *t, const CrossmodFrame *f[POSES]) {
	const CrossmodState *idle = crossmod_state(t, "IDLE"), *talk = crossmod_state(t, "TALK");
	memset(f, 0, POSES * sizeof *f);
	if (!idle) idle = &t->states[0];
	if (idle->n) f[0] = &t->frames[idle->first];
	if (idle->n > 2) { f[1] = f[0] + 1; f[2] = f[0] + 2; }
	if (talk && talk->n) f[3] = &t->frames[talk->first + (talk->n > 1)];
	if (talk && talk->n) f[4] = &t->frames[talk->first];
}

/* every pose in one palette, the picture's middle in the portrait's */
static bool poses_read(const Crossmod *t, Pose pose[POSES], uint16_t pal[16]) {
	const CrossmodFrame *f[POSES];
	poses_of(t, f);
	if (!f[0] || !f[0]->w) return false;
	uint8_t *all = calloc(4, POSES * MUG_W * MUG_H);
	if (!all) return false;
	for (int p = 0; p < POSES; ++p) {
		const CrossmodFrame *g = f[p] && f[p]->w ? f[p] : f[0];
		for (int y = 0; y < MUG_H; ++y)
			for (int x = 0; x < MUG_W; ++x) {
				int gx = x + (g->w - MUG_W) / 2, gy = y + (g->h - MUG_H) / 2;
				if (gx < 0 || gy < 0 || gx >= g->w || gy >= g->h) continue;
				memcpy(all + 4 * ((p * MUG_H + y) * MUG_W + x), t->sheet + 4 * ((size_t)(g->y + gy) * (size_t)t->w + (size_t)(g->x + gx)), 4);
			}
	}
	crossmod_window(all, MUG_W, POSES * MUG_H, 0, 0, MUG_W, POSES * MUG_H, INKS, &pose[0].px[0][0], pal);
	free(all);
	return true;
}

static void tile_of(const Pose *p, int tx, int ty, uint8_t out[32]) {
	for (int b = 0; b < 32; ++b) out[b] = (uint8_t)(p->px[ty * 8 + b / 4][tx * 8 + b % 4 * 2] | p->px[ty * 8 + b / 4][tx * 8 + b % 4 * 2 + 1] << 4);
}

static bool same(const Pose *a, const Pose *b, int tx, int ty) {
	uint8_t s[32], t[32];
	tile_of(a, tx, ty, s);
	tile_of(b, tx, ty, t);
	return !memcmp(s, t, sizeof s);
}

typedef struct { uint8_t tiles[MUG_TILES * 32], parts[POSES][5 * (MUG_TILES + 1)]; int n, len[POSES]; } Mug;

static void part_put(Mug *g, int list, int tile, int tx, int ty, int size, int shape) {
	const uint8_t p[5] = { (uint8_t)tile, (uint8_t)(tx * 8 - MUG_W / 2), (uint8_t)(ty * 8 - MUG_H / 2), (uint8_t)size, (uint8_t)shape };
	memcpy(g->parts[list] + g->len[list], p, sizeof p);
	g->len[list] += (int)sizeof p;
}

/* the whole of the still one, in four parts as BN6's is; then what each other pose changes of it, a tile at a time, or
 * none of that pose where there is no room */
static void mug_cut(Mug *g, const Pose pose[POSES]) {
	static const struct { uint8_t x, y, w, h, size, shape; } whole[] = { { 0, 0, 4, 4, 2, 0 }, { 0, 4, 4, 2, 2, 1 }, { 4, 0, 1, 4, 1, 2 }, { 4, 4, 1, 2, 0, 2 } };
	for (size_t i = 0; i < sizeof whole / sizeof *whole; ++i) {
		for (int l = 0; l < POSES; ++l) part_put(g, l, g->n, whole[i].x, whole[i].y, whole[i].size, whole[i].shape);
		for (int y = 0; y < whole[i].h; ++y)
			for (int x = 0; x < whole[i].w; ++x) tile_of(&pose[0], whole[i].x + x, whole[i].y + y, g->tiles + 32 * g->n++);
	}
	for (int l = 1; l < POSES; ++l) {
		int changed = 0;
		for (int t = 0; t < MUG_W / 8 * (MUG_H / 8); ++t) changed += !same(&pose[0], &pose[l], t % 5, t / 5);
		for (int t = 0; g->n + changed <= MUG_TILES && t < MUG_W / 8 * (MUG_H / 8); ++t) {
			if (same(&pose[0], &pose[l], t % 5, t / 5)) continue;
			--changed;
			part_put(g, l, g->n, t % 5, t / 5, 0, 0);
			tile_of(&pose[l], t % 5, t / 5, g->tiles + 32 * g->n++);
		}
	}
	for (int l = 0; l < POSES; ++l) {
		memset(g->parts[l] + g->len[l], 0xFF, 5);
		g->len[l] += 5;
	}
}

bool crossmod_mug(const Crossmod *talk, size_t most, CrossmodSprite *out) {
	/* (the steps of BN6's MegaMan: still; blinking twice; talking. A list, how long, and 0x80 it stays, 0xC0 again) */
	static const uint8_t steps[] = { 12, 0, 0, 0, 18, 0, 0, 0, 45, 0, 0, 0, 0, 6, 0x80, 0xFF, 0xFF, 0xFF,
		0, 0x28, 0, 1, 1, 0, 2, 5, 0, 1, 2, 0, 0, 0x64, 0, 1, 1, 0, 2, 5, 0, 1, 2, 0xC0, 0xFF, 0xFF, 0xFF,
		4, 7, 0, 0, 6, 0, 3, 7, 0, 0, 7, 0, 3, 7, 0, 0, 7, 0, 3, 7, 0, 0, 8, 0xC0, 0xFF, 0xFF, 0xFF };
	enum { HEAD = 4 + 4 + PICTURE };
	Pose *pose = calloc(POSES, sizeof *pose);
	Mug *g = calloc(1, sizeof *g);
	uint16_t colours[16];
	bool ok = pose && g && poses_read(talk, pose, colours);
	Out o = { ok ? calloc(1, most) : NULL, HEAD, most, false };
	if (ok && o.b) {
		uint8_t w[4], pal[36] = { 0x20 }, *rec = o.b + 8;
		mug_cut(g, pose);
		put32(w, (uint32_t)g->n * 32);
		put32(rec, (uint32_t)mk_put(&o, w, 4) - 4);
		mk_put(&o, g->tiles, (size_t)g->n * 32);
		for (int i = 1; i < 16; ++i) put16(pal + 4 + 2 * i, colours[i]);
		put32(rec + 4, (uint32_t)mk_put(&o, pal, sizeof pal) - 4);
		put32(rec + 8, (uint32_t)mk_put(&o, steps, sizeof steps) - 4);
		mk_align(&o);
		uint32_t lists = 4 * POSES;
		put32(rec + 12, (uint32_t)o.n - 4);
		for (int l = 0; l < POSES; lists += (uint32_t)g->len[l++]) {
			put32(w, lists);
			mk_put(&o, w, 4);
		}
		for (int l = 0; l < POSES; ++l) mk_put(&o, g->parts[l], (size_t)g->len[l]);
		rec[16] = 1;
		rec[18] = LAST;
		memcpy(o.b, (uint8_t[8]){ (uint8_t)g->n, 0, 1, 1, 4 }, 8);
	}
	ok = o.b && !o.full;
	if (ok) *out = (CrossmodSprite){ o.b, o.n, -1, g->n };
	else free(o.b);
	free(g);
	free(pose);
	return ok;
}
