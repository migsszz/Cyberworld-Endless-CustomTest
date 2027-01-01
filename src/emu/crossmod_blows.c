/* crossmod_blows.h. All that lasts from a frame to the next is in the
 * attack's variables and in the objects, so that a state has it. */
#include "crossmod_blows.h"

#include "bn6.h"
#include "bn6_ai.h"
#include "bn6_crossmod.h"
#include "bn6_forms.h"
#include "bn6_link.h"
#include "bn6_navis.h"
#include "bn6_panels.h"

#define SENT      0xA6u      /* a wave's third parameter where it is one of these, its second whose; its fourth: */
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
#define OFF_PANEL 0x40u      /* his BN6_COLL_FLAGS while he is */

static int facing(uint32_t he) { return (hook_read8(he + BN6_T1_ALLIANCE) ^ hook_read8(he + BN6_T1_FLIP)) & 1 ? -1 : 1; }
static int column(uint32_t o) { return hook_read8(o + BN6_T1_PANEL_X); }
static int row(uint32_t o) { return hook_read8(o + BN6_T1_PANEL_Y); }
static bool on_field(int x, int y) { return x >= 1 && x <= BN6_FIELD_COLUMNS_LAST && y >= 1 && y <= 3; }
static uint32_t panel(int x, int y) { return BN6_FIELD_PANELS + BN6_PANEL_SIZE * (uint32_t)(y * BN6_FIELD_COLUMNS + x); }
static bool foe_at(uint32_t he, int x, int y) { return on_field(x, y) && hook_read32(panel(x, y) + BN6_PANEL_FLAGS) & (BN6_PANEL_ENEMIES << (hook_read8(he + BN6_T1_ALLIANCE) & 1)); }

static uint32_t power(const Blow *b, uint32_t he) {
	const int a = (int)kit_attack_of(he);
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

static void lit(int x, int y) { if (on_field(x, y)) hook_write8(panel(x, y) + BN6_PANEL_LIT, 1); }

/* (what flies lights none, as BN6's enemies' do not) */
static void lights(const CrossmodStrike *s, uint32_t he) {
	const int dir = facing(he), x = column(he), y = row(he);
	switch (s->act) {
	case STRIKE_COLUMN: for (int dy = -1; dy <= 1; ++dy) lit(x + dir, y + dy); lit(x + 2 * dir, y); break;
	case STRIKE_REACHES: case STRIKE_JET: for (int i = 1; i <= STRIKE_PANELS; ++i) lit(x + i * dir, y); break;
	case STRIKE_FLAMES: case STRIKE_RIDES: for (int i = 1; i < BN6_FIELD_COLUMNS_LAST; ++i) lit(x + i * dir, y); break;
	case STRIKE_STEPS: lit(steps_to(he) + dir, y); break;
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

static void sends(const Blow *b, uint32_t he, uint32_t how) {
	const int x = column(he) + facing(he);
	if (!on_field(x, row(he))) return;
	KitCall *c = kit_call(BN6_WAVE_SPAWN, (uint32_t)x);
	c->r[1] = (uint32_t)row(he);
	c->r[2] = how & STAYS ? 0 : b->s->element;
	c->r[4] = (how & STAYS ? KIND_STAYS : BN6_WAVE_KIND_FAST) | (uint32_t)b->k << 8 | SENT << 16 | how << 24;
	c->r6 = how & STAYS ? 0 : power(b, he);   /* (a picture alone deals nothing to who steps into it) */
}

bool blows_sent(uint32_t o) { return hook_read8(o + BN6_T1_TYPE) == BN6_T3_WAVE && hook_read8(o + BN6_T1_PARAM + 2) == SENT; }

static void moves_by(uint32_t at, int pixels_65536) { hook_write32(at, hook_read32(at) + (uint32_t)pixels_65536); }

void blows_in(uint32_t o, const CrossmodStrike *s) {
	const uint8_t how = hook_read8(o + BN6_T1_PARAM + 3);
	const uint32_t coll = hook_read32(o + BN6_T1_COLLISION);
	hook_write16(o + BN6_WAVE_LINGERS, 1);
	if (how & STAYS) {
		hook_write16(o + BN6_WAVE_LEFT, s->act == STRIKE_FLIES ? STRIKE_FRIEND : s->each);
		if (coll) hook_write8(coll + BN6_COLL_REGION, 0);
		return;
	}
	hook_write16(o + BN6_WAVE_LEFT, s->each);
	moves_by(o + BN6_WAVE_X, -facing(o) * PANEL_W / 2 * 65536);
	if (how & (FROM_UP | FROM_DOWN)) moves_by(o + PLACE_Y, (how & FROM_UP ? -PANEL_H : PANEL_H) * 65536);
	if (s->push && coll) hook_write8(coll + BN6_COLL_SETUP_ARG, PUSHES);
}

void blows_on(uint32_t o, const CrossmodStrike *s) {
	const uint8_t how = hook_read8(o + BN6_T1_PARAM + 3);
	if (how & STAYS) return;
	moves_by(o + BN6_WAVE_X, facing(o) * PANEL_W * 65536 / s->each);
	if (how & (FROM_UP | FROM_DOWN)) moves_by(o + PLACE_Y, (how & FROM_UP ? PANEL_H : -PANEL_H) * 65536 / s->each);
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

bool blows_next(uint32_t o, const CrossmodStrike *s, HookRegs *r) {
	if (hook_read8(o + BN6_T1_PARAM + 3) & STAYS) {   /* (its time up, where BN6 would wait for its animation's end) */
		hook_write16(o + PLACE_X + 2, BN6_WAVE_HIDDEN);
		hook_write32(o + BN6_T1_STATE, BN6_WAVE_GONE);
		return true;
	}
	const int y = row(o), to = s->act == STRIKE_SEEKS ? towards(o, (int)r->r[0], y) : y;
	r->r[1] = (uint32_t)to;
	hook_write8(o + BN6_T1_PARAM + 3, to > y ? FROM_UP : to < y ? FROM_DOWN : 0);
	return false;
}

/* ---- off his panel and back ---- */

static void leaves(uint32_t he) {
	hook_write8(he + HOME, (uint8_t)column(he));
	hook_write8(he + HOME + 1, (uint8_t)row(he));
	kit_call(BN6_FLAG_SET, OFF_PANEL);
	kit_call(BN6_PANEL_KEPT, (uint32_t)column(he))->r[1] = (uint32_t)row(he);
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

/* ... and as he begins it: where he goes, and his picture */
static void begins(const Blow *b, uint32_t he) {
	const int to = b->s->act == STRIKE_STEPS ? steps_to(he) : column(he);
	if (b->s->act == STRIKE_STEPS || b->s->act == STRIKE_RIDES) leaves(he);
	if (to != column(he)) {
		hook_write8(he + BN6_T1_PANEL_X, (uint8_t)to);
		kit_call(BN6_PLACE_BY_PANEL, 0);
	}
	kit_call(BN6_ANIM_SET, (uint32_t)b->pose);
	if (b->s->act == STRIKE_RIDES) kit_call(BN6_SOUND, KIT_SOUND_RIDE);
}

void blows_step(const Blow *b, uint32_t he, uint32_t r7) {
	const CrossmodStrike *s = b->s;
	const uint32_t aims = b->foe && hook_read8(he + BN6_T1_ALLIANCE) ? AIMS : 0, now = hook_read16(TIME(r7)), t = now - aims;
	const bool away = s->act == STRIKE_STEPS || s->act == STRIKE_RIDES;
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
	blow(b, he, t);
	if (away && t + 1 == s->ends) returns(he);
	if (t >= s->ends) { kit_call(BN6_EXIT_ATTACK, 0); return; }
	hook_write16(TIME(r7), (uint16_t)(now + 1));
}
