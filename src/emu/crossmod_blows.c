/* crossmod_blows.h. All that lasts from a frame to the next is in the
 * attack's variables and in the objects, so that a state has it. */
#include "crossmod_blows.h"

#include <string.h>

#include "bn6.h"
#include "bn6_ai.h"
#include "bn6_crossmod.h"
#include "bn6_forms.h"
#include "bn6_link.h"
#include "bn6_navis.h"
#include "bn6_panels.h"
#include "bytes.h"
#include "rom.h"

#define SENT      0xA6u      /* a wave's third parameter where it is one of these, its second whose; its fourth: */
#define BUS       0x08000000u
#define STAYS     1u         /* ... it stands where it is and strikes nothing, */
#define FROM_UP   2u         /* ... or comes from the row above, */
#define FROM_DOWN 4u         /* ... or the one below */
#define KIND_STAYS 3u        /* BN6's row whose animation is the sprite's third, as BN6_WAVE_KIND_FAST's is its second */
#define AIMS      24u        /* frames a foe's panels are lit before he moves, */
#define BLINK     4u         /* ... so long on and so long off */
#define FOE_BASE  60         /* no blow of his past this, */
#define FOE_RATE  20         /* ... and more an Attack */
#define PANEL_W   40
#define PANEL_H   24
#define RIDE      6          /* pixels a frame */
#define EDGE      130        /* ... to past the last panel's middle */
#define FRIEND_BEFORE 20     /* who throws it for him: before it, */
#define PUSHES    0x61u      /* what its hit does to whom it strikes: a panel back, as BN6's AirShot's */
#define TIME(r7)  ((r7) + 0x10)
#define HOME      0x14       /* the object's panel it goes to next: his own, kept for him while he is off it */
#define PLACE_X   0x34
#define PLACE_Y   0x38
#define ROOM      0x10u      /* BN6_PANEL_FLAGS: one can stand there, */
#define ANYONE    0x0F800000u   /* ... and someone does or will */
#define FLAMES_FOR 0x053Cu   /* BN6's flame: sixty frames, and five panels after its first */
#define FLAME_ALONE 0x0018u  /* ... and one of 24 frames, on its panel alone */
#define EFFECT_BLAST 0u
#define BLAST_UP  8
#define ROW_AT    7          /* his attack's variables: the row a flame is in, */
#define ROOTS_AT  0xC        /* ... and the panels roots are on */
#define ROOTS_FIRST 28       /* frames from what comes up to its first blow, */
#define ROOTS_EACH  12       /* ... and to the next */
#define OFF_PANEL 0x40u      /* his BN6_COLL_FLAGS while he is */

static int facing(uint32_t he) { return (hook_read8(he + BN6_T1_ALLIANCE) ^ hook_read8(he + BN6_T1_FLIP)) & 1 ? -1 : 1; }
static int column(uint32_t o) { return hook_read8(o + BN6_T1_PANEL_X); }
static int row(uint32_t o) { return hook_read8(o + BN6_T1_PANEL_Y); }
static bool on_field(int x, int y) { return x >= 1 && x <= BN6_FIELD_COLUMNS_LAST && y >= 1 && y <= 3; }
static uint32_t panel(int x, int y) { return BN6_FIELD_PANELS + BN6_PANEL_SIZE * (uint32_t)(y * BN6_FIELD_COLUMNS + x); }
static bool foe_at(uint32_t he, int x, int y) { return on_field(x, y) && hook_read32(panel(x, y) + BN6_PANEL_FLAGS) & (BN6_PANEL_ENEMIES << (hook_read8(he + BN6_T1_ALLIANCE) & 1)); }

static uint32_t power(const Blow *b, uint32_t he) {
	const int a = (int)kit_attack_of(he);
	if (b->power) return (uint32_t)b->power;
	const int p = crossmod_strike_power(b->s, a), most = FOE_BASE + FOE_RATE * a;
	return (uint32_t)(b->foe && p > most ? most : p);
}

/* ---- the panels it reaches ---- */

/* the first foe's column down his row, 0 none */
static int foe_ahead(uint32_t he) {
	const int dir = facing(he);
	for (int x = column(he) + dir; on_field(x, row(he)); x += dir)
		if (foe_at(he, x, row(he))) return x;
	return 0;
}

/* where he steps up to for a blow: before the first foe of his row, his own panel where he cannot stand there */
static int steps_to(uint32_t he) {
	const int foe = foe_ahead(he), to = foe - facing(he);
	return foe && on_field(to, row(he)) && (hook_read32(panel(to, row(he)) + BN6_PANEL_FLAGS) & (ROOM | ANYONE)) == ROOM ? to : column(he);
}

/* the row next to `y` a foe ahead of column `x` is nearer to, `y` where one stands in it or none does */
static int towards(uint32_t o, int x, int y) {
	const int dir = facing(o);
	for (; x >= 1 && x <= BN6_FIELD_COLUMNS_LAST; x += dir)
		for (int d = 0; d < 3; ++d) {
			if (foe_at(o, x, y - d)) return d ? y - 1 : y;
			if (foe_at(o, x, y + d)) return d ? y + 1 : y;
		}
	return y;
}

bool blows_near(uint32_t he, int *fx, int *fy) {
	int least = 99;
	for (int y = 1; y <= 3; ++y)
		for (int x = 1; x <= BN6_FIELD_COLUMNS_LAST; ++x) {
			const int dx = x - column(he), dy = y - row(he), far = (dx < 0 ? -dx : dx) * 4 + (dy < 0 ? -dy : dy);
			if (foe_at(he, x, y) && far < least) { least = far; *fx = x; *fy = y; }
		}
	return least < 99;
}

/* the middle of a burst of his */
static bool burst_at(const CrossmodStrike *s, uint32_t he, int *x, int *y) {
	*x = column(he) + facing(he) * (s->where == STRIKE_AT_FOE ? 1 : s->where);
	*y = row(he);
	return s->where != STRIKE_AT_FOE || blows_near(he, x, y);
}

static void lit(int x, int y) { if (on_field(x, y)) hook_write8(panel(x, y) + BN6_PANEL_LIT, 1); }

/* (what flies lights none, as BN6's enemies' do not) */
static void lights(const CrossmodStrike *s, uint32_t he) {
	const int dir = facing(he), x = column(he), y = row(he);
	switch (s->act) {
	case STRIKE_COLUMN: for (int dy = -1; dy <= 1; ++dy) lit(x + dir, y + dy); lit(x + 2 * dir, y); break;
	case STRIKE_REACHES: case STRIKE_JET: for (int i = 1; i <= STRIKE_PANELS; ++i) lit(x + i * dir, y); break;
	case STRIKE_FLAMES: case STRIKE_RIDES: for (int i = 1; i < BN6_FIELD_COLUMNS_LAST; ++i) lit(x + i * dir, y); break;
	case STRIKE_STEPS: lit(steps_to(he) + dir, y); break;
	case STRIKE_BLASTS: {
		int bx, by;
		(void)burst_at(s, he, &bx, &by);
		for (int i = 0; i < 9; ++i) lit(bx + i % 3 - 1, by + i / 3 - 1);
		break;
	}
	case STRIKE_WALKS: lit(x + dir, y); break;
	case STRIKE_SPIKES: for (int i = 1; i <= 3; ++i) { lit(x + 2 * dir, i); lit(x + 3 * dir, i); } break;
	case STRIKE_ROOTS: for (int i = 0; i < 18; ++i) if (foe_at(he, i % 6 + 1, i / 6 + 1)) lit(i % 6 + 1, i / 6 + 1); break;
	default: break;
	}
}

static void strikes(const Blow *b, uint32_t he, int x, int y) {
	if (!on_field(x, y)) return;
	KitCall *c = kit_call(BN6_SWORD_HIT, (uint32_t)x);
	c->r[1] = (uint32_t)y;
	c->r[2] = b->s->element;
	c->r[4] = KIT_ONE_PANEL << 8;
	c->r6 = power(b, he) | KIT_COUNTERS << 16;
}

/* ---- what leaves him ---- */

/* (a wave of his on panel (x, y), its fourth parameter `how`) */
static void sent(const Blow *b, uint32_t he, int x, int y, uint32_t how) {
	if (!on_field(x, y)) return;
	KitCall *c = kit_call(BN6_WAVE_SPAWN, (uint32_t)x);
	c->r[1] = (uint32_t)y;
	c->r[2] = how & STAYS ? 0 : b->s->element;
	c->r[4] = BN6_WAVE_KIND_FAST | (uint32_t)(b->k | b->i << 4) << 8 | SENT << 16 | how << 24;
	c->r6 = how & STAYS ? 0 : power(b, he);   /* (a picture alone deals nothing to who steps into it) */
}

static void sends(const Blow *b, uint32_t he, uint32_t how) {
	const int x = column(he) + facing(he);
	if (!on_field(x, row(he))) return;
	KitCall *c = kit_call(BN6_WAVE_SPAWN, (uint32_t)x);
	c->r[1] = (uint32_t)row(he);
	c->r[2] = how & STAYS ? 0 : b->s->element;
	c->r[4] = (how & STAYS ? KIND_STAYS : BN6_WAVE_KIND_FAST) | (uint32_t)(b->k | b->i << 4) << 8 | SENT << 16 | how << 24;
	c->r6 = how & STAYS ? 0 : power(b, he);
}

bool blows_sent(uint32_t o) { return hook_read8(o + BN6_T1_TYPE) == BN6_T3_WAVE && hook_read8(o + BN6_T1_PARAM + 2) == SENT; }

static void moves_by(uint32_t at, int pixels_65536) { hook_write32(at, hook_read32(at) + (uint32_t)pixels_65536); }

/* ---- an encounter's stars and moons ---- */

/* The eight panels round the middle one of a moon's three by three, from the nearest column's top one: down it, on, up and back */
static const int8_t ring_x[8] = { 0, 0, 0, 1, 2, 2, 2, 1 }, ring_y[8] = { 1, 2, 3, 3, 3, 2, 1, 1 };
#define RING_AT(how)    ((how) & 7)        /* its parameter: where on it, */
#define RING_STEPS(how) ((how) >> 3)       /* ... and how many steps it has gone, */
#define RING_ALL        8                  /* ... of these */
#define MOON_STANDS     20                 /* frames it stands before the first */
#define FALL_X          4                  /* pixels a frame a star comes on, */
#define FALL_Y          5                  /* ... and down */
#define LANDS           3                  /* frames it strikes for as it lands */
#define BETWEEN         10                 /* ... and from one star of a line to the next */

static bool against(uint32_t o) { return hook_read8(o + BN6_T1_ALLIANCE) & 1; }

static void ring_step(uint32_t how, int *dx, int *dy) {
	const int to = (int)RING_AT(how), from = (to + 7) & 7;
	*dx = RING_STEPS(how) ? ring_x[to] - ring_x[from] : 0;
	*dy = RING_STEPS(how) ? ring_y[to] - ring_y[from] : 0;
}

static void moon_in(uint32_t o, const CrossmodStrike *s, uint8_t how) {
	int dx, dy;
	ring_step(how, &dx, &dy);
	hook_write16(o + BN6_WAVE_LEFT, RING_STEPS(how) ? s->each : MOON_STANDS);
	moves_by(o + BN6_WAVE_X, -dx * facing(o) * PANEL_W * 65536);
	moves_by(o + PLACE_Y, -dy * PANEL_H * 65536);
}

static void moon_on(uint32_t o, const CrossmodStrike *s, uint8_t how) {
	int dx, dy;
	ring_step(how, &dx, &dy);
	moves_by(o + BN6_WAVE_X, dx * facing(o) * PANEL_W * 65536 / s->each);
	moves_by(o + PLACE_Y, dy * PANEL_H * 65536 / s->each);
	if (against(o)) lit(column(o), row(o));
}

/* (no harm in it till it lands: what it reaches kept in its parameter) */
static void star_in(uint32_t o, const CrossmodStrike *s, uint32_t coll) {
	hook_write16(o + BN6_WAVE_LEFT, s->each);
	if (coll) {
		hook_write8(o + BN6_T1_PARAM + 3, hook_read8(coll + BN6_COLL_REGION));
		hook_write8(coll + BN6_COLL_REGION, 0);
	}
	moves_by(o + BN6_WAVE_X, -facing(o) * FALL_X * s->each * 65536);
	moves_by(o + PLACE_Y, -FALL_Y * s->each * 65536);
}

static void star_on(uint32_t o, uint8_t reaches) {
	const uint16_t left = hook_read16(o + BN6_WAVE_LEFT);
	const uint32_t coll = hook_read32(o + BN6_T1_COLLISION);
	moves_by(o + BN6_WAVE_X, facing(o) * FALL_X * 65536);
	moves_by(o + PLACE_Y, FALL_Y * 65536);
	if (left <= LANDS && coll) hook_write8(coll + BN6_COLL_REGION, reaches);
	if (against(o) && !(left / BLINK & 1)) lit(column(o), row(o));
}

/* where star `i` of a move comes down: his mark; in a line the three columns of his side from the nearest on; else a panel beside it */
static void star(const Blow *b, uint32_t he, int i) {
	static const int8_t beside[4][2] = { { 0, 0 }, { 0, 1 }, { 1, -1 }, { -1, 0 } };
	const int dir = facing(he);
	int x = b->x, y = b->y;
	if (b->s->line) x = dir < 0 ? 3 - i : 4 + i;
	else if (i) { x += beside[i & 3][0] * dir; y += y == 3 && beside[i & 3][1] > 0 ? -1 : y == 1 && beside[i & 3][1] < 0 ? 1 : beside[i & 3][1]; }
	sent(b, he, x, y, 0);
	kit_call(BN6_SOUND, KIT_SOUND_SPARK);
}

/* the arrows past his own row's, in the next ones */
static void arrows(const Blow *b, uint32_t he) {
	const int y = row(he);
	for (int i = 0; i < (b->s->many ? b->s->many : 1); ++i) sent(b, he, column(he) + facing(he), !i ? y : y < 3 ? y + 1 : y - 1, 0);
	kit_call(BN6_SOUND, KIT_SOUND_THROWN);
}

static void moons(const Blow *b, uint32_t he) {
	const int dir = facing(he);
	for (int i = 0; i < (b->s->many ? b->s->many : 1); ++i) {
		const int at = (b->y - 1 + i * RING_ALL / 2) & 7;
		sent(b, he, b->x + ring_x[at] * dir, ring_y[at], (uint32_t)at);
	}
	kit_call(BN6_SOUND, KIT_SOUND_THROWN);
}

static void boss_blow(const Blow *b, uint32_t he, uint32_t t) {
	const CrossmodStrike *s = b->s;
	const uint32_t past = t - s->at;
	/* (a moon's first panel lit before it is there) */
	if (s->act == STRIKE_CIRCLES && t + AIMS >= s->at && t < s->at && !(t / BLINK & 1) && b->foe && against(he))
		for (int i = 0; i < (s->many ? s->many : 1); ++i) lit(b->x + ring_x[(b->y - 1 + i * 4) & 7] * facing(he), ring_y[(b->y - 1 + i * 4) & 7]);
	if (t < s->at) return;
	if (s->act == STRIKE_FALLS && (s->line ? !(past % BETWEEN) : !past))
		for (int i = s->line ? (int)(past / BETWEEN) : 0; i < (s->many ? s->many : 1); ++i) { star(b, he, i); if (s->line) break; }
	if (s->act == STRIKE_FLIES && !past) arrows(b, he);
	if (s->act == STRIKE_CIRCLES && !past) moons(b, he);
	if (s->act == STRIKE_WARPS && !past) {
		hook_write8(he + BN6_T1_PANEL_X, hook_read8(he + HOME));
		hook_write8(he + BN6_T1_PANEL_Y, hook_read8(he + HOME + 1));
		kit_call(BN6_PLACE_BY_PANEL, 0);
	}
}

/* what flies in so many rows at once: all three, or two of them by chance */
static void flights(const Blow *b, uint32_t he) {
	const int but = b->s->rows < 3 ? (int)(hook_read32(BN6_BATTLE_TIMER) % 3) + 1 : 0;
	for (int y = 1; y <= 3; ++y) if (y != but) sent(b, he, column(he) + facing(he), y, 0);
	kit_call(BN6_SOUND, KIT_SOUND_THROWN);
}

/* his burner over the nearest foe's column, its fire all down it */
static void burns(const Blow *b, uint32_t he) {
	int x = column(he) + 3 * facing(he), y = row(he);
	(void)blows_near(he, &x, &y);
	if (!on_field(x, 1)) return;
	sent(b, he, x, 1, STAYS);
	for (y = 1; y <= 3; ++y) strikes(b, he, x, y);
	kit_call(BN6_SOUND, KIT_SOUND_FLAME);
}

void blows_beside(const Blow *b, uint32_t he) {
	if (b->s->act == STRIKE_BURNS) burns(b, he);
	else flights(b, he);
}

/* an explosion and its hit on one panel */
static void blast(const Blow *b, uint32_t he, int x, int y) {
	if (!on_field(x, y)) return;
	strikes(b, he, x, y);
	KitCall *c = kit_call(BN6_SPAWN_EFFECT, 0);
	c->r[1] = (uint32_t)((x * PANEL_W - 140) * 65536);
	c->r[2] = (uint32_t)((y * PANEL_H - 20) * 65536);
	c->r[3] = BLAST_UP * 65536u;
	c->r[4] = EFFECT_BLAST;
}

/* three by three panels at once, or the `n`-th of his on one of them: the foe's own, then any round it */
static void blasts(const Blow *b, uint32_t he, int n) {
	int x, y;
	if (!burst_at(b->s, he, &x, &y) && b->s->where == STRIKE_AT_FOE) n = 0;
	if (!b->s->many) for (int i = 0; i < 9; ++i) blast(b, he, x + i % 3 - 1, y + i / 3 - 1);
	else {
		const int at = n ? (int)(hook_read32(BN6_BATTLE_TIMER) + (uint32_t)n * 4) % 9 : 4, dx = at % 3 - 1, dy = at / 3 - 1;
		blast(b, he, on_field(x + dx, y + dy) ? x + dx : x, on_field(x + dx, y + dy) ? y + dy : y);
	}
	kit_call(BN6_SOUND, KIT_SOUND_BLAST);
}

/* a flame of BN6's on the `n`-th panel before him, its row a step nearer a foe's each time (kept in his attack's) */
static void walks(const Blow *b, uint32_t he, uint32_t r7, int n) {
	const int x = column(he) + facing(he) * (n + 1);
	const int y = n ? towards(he, x, hook_read8(r7 + ROW_AT)) : row(he);
	hook_write8(r7 + ROW_AT, (uint8_t)y);
	if (!on_field(x, y)) return;
	KitCall *c = kit_call(BN6_FLAME_SPAWN, (uint32_t)x);
	c->r[1] = (uint32_t)y;
	c->r[2] = b->s->element;
	c->r[4] = FLAME_ALONE;
	c->r6 = power(b, he);
	c->r7 = 0;
	kit_call(BN6_SOUND, KIT_SOUND_FLAME);
}

/* what comes up under every foe there is, and strikes where they were `many` times (the panels a bit each in his attack's) */
static void roots(const Blow *b, uint32_t he, uint32_t r7, uint32_t past) {
	uint32_t at = hook_read32(r7 + ROOTS_AT);
	if (!past) {
		at = 0;
		for (int i = 0; i < 18; ++i) {
			if (!foe_at(he, i % 6 + 1, i / 6 + 1)) continue;
			at |= 1u << i;
			sent(b, he, i % 6 + 1, i / 6 + 1, STAYS);
		}
		hook_write32(r7 + ROOTS_AT, at);
		kit_call(BN6_SOUND, KIT_SOUND_BLOW);
	}
	if (past < ROOTS_FIRST || (past - ROOTS_FIRST) % ROOTS_EACH || (past - ROOTS_FIRST) / ROOTS_EACH >= b->s->many) return;
	for (int i = 0; i < 18; ++i) if (at >> i & 1) strikes(b, he, i % 6 + 1, i / 6 + 1);
}

/* his own panel made holy, a tenth of his HP for it */
static void blesses(uint32_t he) {
	const uint16_t hp = hook_read16(he + BN6_T1_HP);
	hook_write16(he + BN6_T1_HP, (uint16_t)(hp - hp / 10));
	KitCall *c = kit_call(BN6_SET_PANEL_TYPE, (uint32_t)column(he));
	c->r[1] = (uint32_t)row(he);
	c->r[2] = BN6_PANEL_HOLY;
	kit_call(BN6_SOUND, KIT_SOUND_BLESSES);
}

/* (a held chip's, and B and back's) */
static void other(const Blow *b, uint32_t he, uint32_t r7, uint32_t past) {
	const CrossmodStrike *s = b->s;
	const int n = s->each ? (int)(past / s->each) : 0;
	const bool beat = s->each && past % s->each == 0;
	if (s->act == STRIKE_FLIES && !past) {
		if (s->rows) flights(b, he);
		else { sends(b, he, 0); kit_call(BN6_SOUND, KIT_SOUND_THROWN); }
	}
	if (s->act == STRIKE_BLESSES && !past) blesses(he);
	if (s->act == STRIKE_BLASTS && (s->many ? beat && n < s->many : !past)) {
		if (n && b->pose >= 0) kit_call(BN6_ANIM_SET, (uint32_t)b->pose);
		blasts(b, he, n);
	}
	if (s->act == STRIKE_WALKS && beat && n < BN6_FIELD_COLUMNS_LAST - 1) walks(b, he, r7, n);
	if (s->act == STRIKE_ROOTS) roots(b, he, r7, past);
}

void blows_in(uint32_t o, const CrossmodStrike *s) {
	const uint8_t how = hook_read8(o + BN6_T1_PARAM + 3);
	const uint32_t coll = hook_read32(o + BN6_T1_COLLISION);
	hook_write16(o + BN6_WAVE_LINGERS, 1);
	if (s->act == STRIKE_CIRCLES) { moon_in(o, s, how); return; }
	if (s->act == STRIKE_FALLS) { star_in(o, s, coll); return; }
	if (how & STAYS) {
		hook_write16(o + BN6_WAVE_LEFT, s->act == STRIKE_FLIES ? STRIKE_FRIEND : s->each);
		if (coll) hook_write8(coll + BN6_COLL_REGION, 0);
		return;
	}
	hook_write16(o + BN6_WAVE_LEFT, s->each);
	if (s->act != STRIKE_SPIKES) moves_by(o + BN6_WAVE_X, -facing(o) * PANEL_W / 2 * 65536);
	if (how & (FROM_UP | FROM_DOWN)) moves_by(o + PLACE_Y, (how & FROM_UP ? -PANEL_H : PANEL_H) * 65536);
	if (s->push && coll) hook_write8(coll + BN6_COLL_SETUP_ARG, PUSHES);
}

void blows_on(uint32_t o, const CrossmodStrike *s) {
	const uint8_t how = hook_read8(o + BN6_T1_PARAM + 3);
	if (s->act == STRIKE_CIRCLES) { moon_on(o, s, how); return; }
	if (s->act == STRIKE_FALLS) { star_on(o, how); return; }
	if (how & STAYS) return;
	if (s->boss && against(o)) lit(column(o), row(o));
	if (s->act != STRIKE_SPIKES) moves_by(o + BN6_WAVE_X, facing(o) * PANEL_W * 65536 / s->each);
	if (how & (FROM_UP | FROM_DOWN)) moves_by(o + PLACE_Y, (how & FROM_UP ? PANEL_H : -PANEL_H) * 65536 / s->each);
}

/* (its time up, where BN6 would wait for its animation's end) */
static bool gone(uint32_t o) {
	hook_write16(o + PLACE_X + 2, BN6_WAVE_HIDDEN);
	hook_write32(o + BN6_T1_STATE, BN6_WAVE_GONE);
	return true;
}

bool blows_next(uint32_t o, const CrossmodStrike *s, HookRegs *r) {
	const uint8_t how = hook_read8(o + BN6_T1_PARAM + 3);
	if (s->act == STRIKE_CIRCLES) {
		const int from = RING_AT(how), to = (from + 1) & 7;
		if (RING_STEPS(how) >= RING_ALL) return gone(o);
		r->r[0] = (uint32_t)(column(o) + (ring_x[to] - ring_x[from]) * facing(o));
		r->r[1] = (uint32_t)ring_y[to];
		hook_write8(o + BN6_T1_PARAM + 3, (uint8_t)(to | (RING_STEPS(how) + 1) << 3));
		return false;
	}
	if (s->act == STRIKE_FALLS || how & STAYS) return gone(o);
	if (s->act == STRIKE_SPIKES) {   /* (down the column, or up it) */
		r->r[0] = (uint32_t)column(o);
		r->r[1] = (uint32_t)(row(o) + (how & FROM_UP ? 1 : -1));
		return r->r[1] >= 1 && r->r[1] <= 3 ? false : gone(o);
	}
	const int y = row(o), to = s->act == STRIKE_SEEKS ? towards(o, (int)r->r[0], y) : y;
	r->r[1] = (uint32_t)to;
	hook_write8(o + BN6_T1_PARAM + 3, to > y ? FROM_UP : to < y ? FROM_DOWN : 0);
	return false;
}

/* ---- off his panel and back ---- */

static void leaves(uint32_t he, int x, int y) {
	hook_write8(he + HOME, (uint8_t)x);
	hook_write8(he + HOME + 1, (uint8_t)y);
	kit_call(BN6_FLAG_SET, OFF_PANEL);
	kit_call(BN6_PANEL_KEPT, (uint32_t)x)->r[1] = (uint32_t)y;
	kit_call(BN6_COLL_REGION_CLEAR, 0);
}

static void returns(uint32_t he) {
	const uint32_t x = hook_read8(he + HOME), y = hook_read8(he + HOME + 1);
	hook_write8(he + BN6_T1_PANEL_X, (uint8_t)x);
	hook_write8(he + BN6_T1_PANEL_Y, (uint8_t)y);
	kit_call(BN6_PANEL_GIVEN_BACK, x)->r[1] = y;
	kit_call(BN6_PLACE_BY_PANEL, 0);
	kit_call(BN6_COLL_PANELS, 0);
	kit_call(BN6_COLL_REGION_BACK, 1);
	kit_call(BN6_FLAG_CLEAR, OFF_PANEL);
}

/* (on till he is off the field) */
static bool rides(const Blow *b, uint32_t he) {
	const int dir = facing(he), x = (int32_t)hook_read32(he + PLACE_X) / 65536 + dir * RIDE, was = column(he);
	if (x * dir > EDGE) return false;
	const int at = (x + PANEL_W * 4) / PANEL_W;   /* (a panel's middle 40 pixels from the next's, the first's at -100) */
	hook_write32(he + PLACE_X, (uint32_t)(x * 65536));
	if (at != was && on_field(at, row(he))) {
		hook_write8(he + BN6_T1_PANEL_X, (uint8_t)at);
		strikes(b, he, at, row(he));
	}
	return true;
}

/* ---- a frame of it ---- */

/* (the blow's own frame, and those after it) */
/* ... those that go down his own row from where he stands, `past` frames on */
static void blow_row(const Blow *b, uint32_t he, uint32_t past) {
	const CrossmodStrike *s = b->s;
	const int dir = facing(he), x = column(he), y = row(he);
	switch (s->act) {
	case STRIKE_REACHES:
		if (past % s->each || past / s->each >= STRIKE_PANELS) break;
		if (!past) kit_call(BN6_SOUND, KIT_SOUND_THROWN);
		strikes(b, he, x + dir * (int)(past / s->each + 1), y);
		break;
	case STRIKE_FLAMES:
		if (!past && on_field(x + dir, y)) {
			KitCall *c = kit_call(BN6_FLAME_SPAWN, (uint32_t)(x + dir));
			c->r[1] = (uint32_t)y;
			c->r[2] = s->element;
			c->r[4] = FLAMES_FOR;
			c->r6 = power(b, he);
			c->r7 = 0;
		}
		if (past % 16 == 0 && past < 48) kit_call(BN6_SOUND, KIT_SOUND_FLAME);
		break;
	case STRIKE_JET:
		if (!past) sends(b, he, STAYS);
		if (past % 15 || past >= s->each) break;
		kit_call(BN6_SOUND, KIT_SOUND_FLAME);
		for (int i = 1; i <= STRIKE_PANELS; ++i) strikes(b, he, x + i * dir, y);
		break;
	case STRIKE_STEPS:
		if (past) break;
		strikes(b, he, x + dir, y);
		kit_call(BN6_SOUND, KIT_SOUND_BLOW);
		if (on_field(x + dir, y)) kit_call(BN6_PANEL_BREAK, (uint32_t)(x + dir))->r[1] = (uint32_t)y;
		break;
	default: break;
	}
}

static void blow(const Blow *b, uint32_t he, uint32_t t) {
	const CrossmodStrike *s = b->s;
	const int dir = facing(he), x = column(he), y = row(he);
	const uint32_t past = t - s->at;
	/* (who throws it for him is there a moment before) */
	if (s->act == STRIKE_FLIES && s->stays && t + FRIEND_BEFORE == s->at) sends(b, he, STAYS);
	if (t < s->at) return;
	switch (s->act) {
	case STRIKE_FLIES: case STRIKE_SEEKS:
		if (!past) { sends(b, he, 0); kit_call(BN6_SOUND, s->element == 1 ? KIT_SOUND_FLAME : KIT_SOUND_THROWN); }
		break;
	case STRIKE_COLUMN:
		if (past) break;
		sends(b, he, STAYS);
		kit_call(BN6_SOUND, KIT_SOUND_SPARK);
		for (int dy = -1; dy <= 1; ++dy) strikes(b, he, x + dir, y + dy);
		strikes(b, he, x + 2 * dir, y);   /* (the middle one's tail) */
		break;
	case STRIKE_SPIKES:
		if (past && past != s->each) break;
		sent(b, he, x + dir * (past ? 3 : 2), past ? 3 : 1, past ? FROM_DOWN : FROM_UP);
		kit_call(BN6_SOUND, KIT_SOUND_THROWN);
		break;
	default: blow_row(b, he, past); break;
	}
}

/* ... and as he begins it: where he goes, and his picture */
static void begins(const Blow *b, uint32_t he) {
	if (b->s->act == STRIKE_WARPS) {
		leaves(he, b->x, b->y);
		kit_call(BN6_ANIM_SET, (uint32_t)b->pose);
		return;
	}
	const int to = b->s->act == STRIKE_STEPS ? steps_to(he) : column(he);
	if (b->s->act == STRIKE_STEPS || b->s->act == STRIKE_RIDES) leaves(he, column(he), row(he));
	if (to != column(he)) {
		hook_write8(he + BN6_T1_PANEL_X, (uint8_t)to);
		kit_call(BN6_PLACE_BY_PANEL, 0);
	}
	if (b->pose >= 0) kit_call(BN6_ANIM_SET, (uint32_t)b->pose);
	if (b->s->act == STRIKE_RIDES) kit_call(BN6_SOUND, KIT_SOUND_RIDE);
}

void blows_step(const Blow *b, uint32_t he, uint32_t r7) {
	const CrossmodStrike *s = b->s;
	const uint32_t aims = !s->boss && b->foe && hook_read8(he + BN6_T1_ALLIANCE) ? AIMS : 0, now = hook_read16(TIME(r7)), t = now - aims;
	const bool away = s->act == STRIKE_STEPS || s->act == STRIKE_RIDES || s->act == STRIKE_WARPS;
	if (!now) {
		kit_call(BN6_ATTACK_STANDS, 0);
		kit_call(BN6_ATTACK_LOCKED, 0);
		kit_call(BN6_FLAG_SET, BN6_FLAG_ACTING);
	}
	if (now < aims) {
		if (!(now / BLINK & 1)) lights(s, he);
		hook_write16(TIME(r7), (uint16_t)(now + 1));
		return;
	}
	if (!t) begins(b, he);
	if (s->hold && t == s->hold && b->held >= 0) kit_call(BN6_ANIM_SET, (uint32_t)b->held);
	/* (he rides for as long as there is a row before him) */
	if (s->act == STRIKE_RIDES && t == s->at && rides(b, he)) return;
	if (s->boss) boss_blow(b, he, t);
	else if (s->other) { if (t >= s->at) other(b, he, r7, t - s->at); }
	else blow(b, he, t);
	if (away && t + 1 == s->ends) returns(he);
	if (t >= (s->line ? (uint32_t)(s->at + (s->many - 1) * BETWEEN + 2) : s->ends)) { kit_call(BN6_EXIT_ATTACK, 0); return; }
	hook_write16(TIME(r7), (uint16_t)(now + 1));
}

/* (an animation's one frame, its pieces named from past the sprite's first word: tiles, palettes, a list of lists, its objects) */
uint32_t blows_ice(uint8_t out[BLOWS_ICE]) {
	enum { ANIMS = 2, FRAME = 4 * ANIMS, FRAME_SIZE = 20, PALETTE = 0x20, PALETTES = 8, LISTS = 8, OBJECTS = 0x14, LOOPS = 0xC0 };
	const uint32_t word = rom_u32(rom_u32(R.layout->sprite_lists + 4 * BN6_SPRITES_ATTACKS) - BUS + 4 * BN6_CUBES_SPRITE), base = word - BUS + 4;
	if (word < BUS || base >= ROM_SIZE - 0x2000u || R.data[base - 1] <= BN6_CUBES_ICE) return 0;
	const uint32_t frame = base + rom_u32(base + 4 * BN6_CUBES_ICE);
	uint32_t from[4], at = FRAME + FRAME_SIZE;
	for (uint32_t i = 0; i < 4; ++i) {
		from[i] = base + rom_u32(frame + 4 * i);
		if (from[i] >= ROM_SIZE - 0x1000u) return 0;
	}
	const uint32_t tiles = rom_u32(from[0]), size[4] = { 4 + tiles, 4 + PALETTES * PALETTE, 4 + LISTS, 4 + OBJECTS };
	if (tiles > BLOWS_ICE - 0x180u) return 0;
	memset(out, 0, BLOWS_ICE);
	memcpy(out, R.data + base - 4, 3);
	out[3] = ANIMS;
	for (uint32_t i = 0; i < ANIMS; ++i) put32(out + 4 + 4 * i, FRAME);
	for (uint32_t i = 0; i < 4; ++i, at = (at + 3u) & ~3u) {
		put32(out + 4 + FRAME + 4 * i, at);
		memcpy(out + 4 + at, R.data + from[i], size[i]);
		for (uint32_t p = 0; i == 1 && p < PALETTES; ++p) memcpy(out + 8 + at + PALETTE * p, R.data + from[i] + 4 + PALETTE, PALETTE);   /* (whichever a wave picks) */
		at += size[i];
	}
	out[4 + FRAME + 16] = 10, out[4 + FRAME + 18] = LOOPS;
	return 4 + at;
}
