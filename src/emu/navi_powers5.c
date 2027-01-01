/* navi_powers5.h */
#include "navi_powers5.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "bn5.h"
#include "bn5_ds.h"
#include "bn6.h"
#include "bn6_attacks.h"
#include "bn6_crossmod.h"
#include "bn6_forms.h"
#include "bn6_link.h"
#include "bn6_panels.h"
#include "bytes.h"
#include "claims.h"
#include "emu.h"
#include "free_space.h"
#include "hook.h"
#include "navi_played.h"
#include "rom.h"
#include "rom_ds.h"
#include "soul_room.h"
#include "soulchips.h"
#include "soulkinds.h"
#include "soulpower.h"
#include "xattack_grow.h"
#include "xchips_code.h"
#include "xnavi.h"
#include "xnavi_recipe.h"
#include "xsong.h"
#include "xvirus_dispatch.h"
#include "xvirus_grow.h"

#define BUS        0x08000000u
#define CLAIMS     "BN5's Navis' own attacks (navi_powers5.c)"
enum { PROTO = 1, GYRO, SEARCH, NAPALM, MAGNET, MEDDY, COLONEL, SHADOW, NUMBER, TOMAHAWK, KNIGHT, TOAD };

/* ---- what BN5 gives each (its NaviStats' rows and damage groups: docs/rom/bn5-navis-played.md) ---- */

enum { ARMOR = 1, FLOATS = 2, AIR = 4, UNDERSHIRT = 8 };
typedef struct {
	uint8_t times;       /* BN5's power attack whose charge times are his charged shot's, 0 he has none, */
	uint8_t chips;       /* ... and his held chips', 0 none, */
	int8_t kind;         /* ... the kind of chip he charges */
	uint8_t element, has;
	uint8_t flags;       /* his attack's own (its variables' +0xA) */
	uint8_t power[7];    /* its damage by Attack */
} Powers;
static const Powers powers[NAVI_POWERS5_LAST + 1] = {
	[GYRO] = { 0x28, 0, -1, 0, FLOATS | AIR, 0x8A, { 20, 20, 20, 30, 30, 30, 30 } },
	[SEARCH] = { 0x3F, 0, -1, 0, 0, 0x8A, { 10, 10, 10, 10, 10, 10, 15 } },
	[NAPALM] = { 0, 0x29, KIND_FIRE, 1, 0, 0x82, { 5, 5, 5, 5, 5, 7, 7 } },
	[MAGNET] = { 0x26, 0x2A, KIND_ELEC, 3, ARMOR | FLOATS | AIR, 0x8A, { 40, 40, 40, 50, 50, 60, 60 } },
	[MEDDY] = { 0x3B, 0, -1, 0, 0, 0x94, { 80, 80, 80, 80, 80, 80, 100 } },
	[COLONEL] = { 0x46, 0, -1, 0, 0, 0x94, { 50, 50, 60, 60, 70, 70, 70 } },
	[SHADOW] = { 0x24, 0, -1, 0, FLOATS, 0x94, { 60, 60, 60, 80, 80, 100, 100 } },
	[NUMBER] = { 0x3D, 0, -1, 0, 0, 0x94, { 10, 10, 10, 10, 10, 20, 20 } },
	[TOMAHAWK] = { 0x3C, 0x2B, KIND_WOOD, 4, ARMOR | UNDERSHIRT, 0x94, { 60, 60, 60, 60, 60, 80, 80 } },
	[KNIGHT] = { 0x10, 0, -1, 0, ARMOR, 0x9E, { 80, 80, 80, 100, 100, 120, 120 } },
	[TOAD] = { 0x2E, 0x2C, KIND_AQUA, 2, 0, 0x94, { 100, 100, 100, 100, 100, 100, 100 } },
};
/* (ProtoMan's are BN6's own, the row BN6 plays him by: bn6_link.h's BN6_PLAYED_NAVIS) */
#define PROTO_ROW 11

/* ---- BN5's routines where they stand in BN6, moved with its Navis and chips ---- */

#define MOVED(block, at, from) ((at) + (from) - (block))
#define GYRO_GATLING  MOVED(0x080C7D54u, XN_TEAM_CODE + 0x3B00u, 0x080C807Cu)   /* his shot at a foe's panel: r0 and r1 it, r2 its element, r4 1, r6 its damage */
#define GYRO_TORNADO  MOVED(0x080C827Cu, XN_TEAM_CODE + 0x3F00u, 0x080C8374u)   /* ... and his propeller's wind: r4 its parameters */
#define NAPALM_SHOT   MOVED(0x080C6C08u, XC_CODE + 0x87B0u, 0x080C6E0Eu)        /* a vulcan's shot: r3 its height's, r4 what it leaves */
#define MUZZLE        MOVED(0x080B9A5Cu, XN_OBJECTS, 0x080B9CAEu)               /* a muzzle's flash: r4 whose, r7 the word it is kept in */
#define MAGNET_BALL   MOVED(0x080D236Cu, XN_TEAM_CODE + 0xB600u, 0x080D27BCu)   /* his magnet: r0 and r1 where, r2 3, r4 4 */
#define MEDDY_CAPSULE MOVED(0x080C6000u, XN_TEAM_CODE + 0xDC00u, 0x080C63C0u)   /* her capsule: r0 and r1 the panel, r3 and r6 its damage */
#define NUMBER_DICE   MOVED(0x080C5014u, XN_CODE + 0x8900u, 0x080C5346u)        /* his die: r4 its eyes and its panel, r1 to r3 from where */
#define COLONEL_CUT   MOVED(0x080F80E4u, XN_CODE + 0x0u, 0x080F8A96u)           /* his charged shot, whole: his variables' +0x16 the panel it is at */
#define COLONEL_FINDS MOVED(0x080BA368u, XC_CODE + 0x9D70u, 0x080BA634u)        /* ... the foe nearest him, r0 and r1 */
#define SHADOW_STAR   MOVED(0x080F9228u, XN_CODE + 0x3C00u, 0x080F96D8u)        /* his leap and his shuriken, whole */
#define KNIGHT_BALL   MOVED(0x080FB764u, XN_CODE + 0xF000u, 0x080FC0DCu)        /* his ball about him, whole */
#define BN6_RANDOM    0x08001532u
#define PUSHES        0xB500u   /* a routine's push {..lr}, its registers aside */

/* ... and BN6's own (r5 the object) */
#define LOAD_SPRITE   0x080026E4u   /* r0 0x80, r1 the list times four, r2 the number */
#define SPRITE_FIRST  0x08002F90u
#define SPRITE_FRAME  0x08002DA4u
#define SPRITE_UPDATE 0x080026A4u
#define SPRITE_SHADOW 0x08002D80u
#define PALETTE_SIDE  0x0800E456u   /* ... r0 to */
#define PALETTE_SET   0x08002F5Cu
#define COLL_NEW      0x08019892u   /* ... r0 to */
#define COLL_SET      0x08019FB4u   /* r1 its hits, r2 whom, r3 how */
#define COLL_POWER    0x0801A018u
#define COLL_FLINCH   0x0801A140u
#define COLL_TAKE     0x0801A00Eu
#define COLL_HIT      0x0801A0D4u
#define COLL_MOVES    0x0801A04Cu
#define COLL_OFF      0x0801A074u
#define COLL_ON       0x0801A07Cu
#define OBJECT_ENDS   0x08003458u
#define OBJECT_DRAWS  0x0801BBACu
#define FIGHT_OVER    0x0800A18Eu
#define TIME_STOPS    0x0800A098u
#define TO_PANEL      0x0800E2ACu   /* its panel from where it is, */
#define TO_PLACE      0x0800E29Cu   /* ... and where it is from its panel */
#define PANEL_LEFT    0x0801BB1Cu   /* r0 and r1 a panel: kept for him while he is off it, */
#define PANEL_BACK    0x0801BB46u   /* ... and let go */
#define STATE_SET     0x08010312u
#define STATE_CLEAR   0x0801031Cu
#define COUNTERED     0x0800E9DCu   /* r0 the frames he can be countered in */
#define ROOTED        0x0800E5E2u   /* r0 0 where he cannot leave his panel */
#define PANEL_HIT     0x080C6BDAu   /* a hit of one panel: r0 and r1 it, r2 its element, r3 its height, r4 what it does, r6 its damage, r7 */
#define EFFECT        0x080E1932u   /* an image, r4 which, r1 to r3 where */
static const uint32_t expected[] = { COLL_NEW, PANEL_LEFT, PANEL_HIT, EFFECT };   /* (each begins with a push) */

/* ---- calls of the game's code, one after another, from C ---- */

typedef struct Calls Calls;
typedef void (*Then)(Calls *q, uint32_t r0, uint32_t r1, uint32_t r5);
typedef struct { uint32_t fn, r[5], r6, r7; bool after; Then then; } Call;
struct Calls { Call call[20]; int n, at; uint32_t r5, r7, next; };
enum { ATTACK, AXE, QUEUES };
static Calls queues[HOOK_CORES][QUEUES];   /* (within a frame alone) */

static void none(Calls *q, uint32_t fn, uint32_t r0) {
	if (q->n < 20) q->call[q->n++] = (Call){ .fn = fn, .r = { r0 }, .r7 = q->r7 };
}
static Call *call(Calls *q, uint32_t fn, uint32_t r0) {
	none(q, fn, r0);
	return &q->call[q->n - 1];
}
/* ... its r0 what the one before it gave */
static void after(Calls *q, uint32_t fn) { call(q, fn, 0)->after = true; }

/* (a trampoline's second hook, come back to after each) */
static HookAct next_call(HookRegs *r, void *user) {
	Calls *q = &queues[hook_slot()][(uintptr_t)user];
	const uint32_t r0 = r->r[0], r1 = r->r[1], r5 = r->r[5];
	if (q->at && q->at <= q->n && q->call[q->at - 1].then) q->call[q->at - 1].then(q, r0, r1, r5);
	r->r[5] = q->r5;
	r->r[7] = q->r7;
	if (q->at >= q->n) { q->at = q->n = 0; return HOOK_CONTINUE; }
	const Call *c = &q->call[q->at++];
	memcpy(r->r, c->r, sizeof c->r);
	if (c->after) r->r[0] = r0;
	r->r[6] = c->r6;
	r->r[7] = c->r7;
	r->lr = q->next | 1;
	r->r[12] = c->fn | 1;
	return HOOK_JUMP;
}

/* ---- where he is ---- */

static int facing(uint32_t he) { return (hook_read8(he + BN6_T1_ALLIANCE) ^ hook_read8(he + BN6_T1_FLIP)) & 1 ? -1 : 1; }
static uint32_t column(uint32_t o) { return hook_read8(o + BN6_T1_PANEL_X); }
static uint32_t row(uint32_t o) { return hook_read8(o + BN6_T1_PANEL_Y); }
static uint32_t ahead(uint32_t he, int n) { return (uint32_t)((int)column(he) + n * facing(he)); }
static bool on_field(int x) { return x >= 1 && x <= BN6_FIELD_COLUMNS_LAST; }
#define PLACE_X 0x34
#define PLACE_Y 0x38
#define PLACE_UP 0x3C
#define STANDS 0x10u          /* BN6_PANEL_FLAGS: one can stand there, */
#define ANYONE 0x0F800000u    /* ... and someone does or will */
static uint32_t flags_of(int x, int y) { return hook_read32(BN6_FIELD_PANELS + BN6_PANEL_SIZE * (uint32_t)(y * BN6_FIELD_COLUMNS + x) + BN6_PANEL_FLAGS); }
static bool foe_at(uint32_t he, int x, int y) { return flags_of(x, y) & (BN6_PANEL_ENEMIES << (hook_read8(he + BN6_T1_ALLIANCE) & 1)); }

/* ---- his attacks: r5 he, r7 the attack's variables, +1 the step, +3 which, +8 its damage, +0x10 the frames ---- */

#define STEP(r7) hook_read8((r7) + 1)
#define TIME(r7) hook_read16((r7) + 0x10)
#define POWER(r7) hook_read16((r7) + 8)
#define OWN(anim) ((anim) - 0x10 + NAVI_POWERS5_ANIMS)
enum { CHARGED = 0, GATLING = 1 };

static volatile int who;
static uint32_t family, sound_tornado, sound_axe;

static void step(uint32_t r7, int to) {
	hook_write8(r7 + 1, (uint8_t)to);
	hook_write16(r7 + 0x10, 0);
}
static void shows(uint32_t he, uint32_t anim) { hook_write8(he + BN6_T1_ANIM, (uint8_t)anim); }
static void ends(Calls *q) {
	shows(q->r5, 0);
	none(q, BN6_EXIT_ATTACK, 0);
}

/* his propeller's wind after four frames, and thirty till he moves */
static void gyro(Calls *q, uint32_t he, uint32_t t) {
	if (!t) shows(he, OWN(0x11));
	if (t == 4) {
		Call *c = call(q, GYRO_TORNADO, ahead(he, 1));
		c->r[1] = row(he);
		c->r[4] = 0x11E;
		c->r6 = POWER(q->r7);
		none(q, BN6_SOUND, sound_tornado);
	}
	if (t == 34) ends(q);
}

/* ... and his guns as he flies over a hole: a shot at every foe's panel */
static void gyro_gatling(Calls *q, uint32_t he, uint32_t t) {
	if (!t) {
		shows(he, OWN(0x15));
		none(q, BN6_SOUND, 0xB9);
		for (int k = 0; k < 18; ++k) {
			if (!foe_at(he, 1 + k % 6, 1 + k / 6)) continue;
			Call *c = call(q, GYRO_GATLING, 1 + (uint32_t)k % 6);
			c->r[1] = 1 + (uint32_t)k / 6;
			c->r[4] = 1;
			c->r6 = POWER(q->r7);
		}
	}
	if (t == 10) ends(q);
}

static void random_height(Calls *q, uint32_t r0, uint32_t r1, uint32_t r5) {
	(void)r1, (void)r5;
	q->call[q->at].r[3] = (uint32_t)(8 * ((r0 & 3) + 1)) << 16;
}

/* a shot every nine frames while B is down; a step ends it */
static void napalm(Calls *q, uint32_t he, uint32_t t) {
	const uint32_t ai = hook_read32(he + BN6_T1_AI_DATA), held = hook_read16(ai + BN6_AI_HELD);
	if (!t) {
		none(q, BN6_ANIM_SET, 0xE);
		none(q, BN6_FLAG_SET, BN6_FLAG_ACTING);
	}
	if (t == 1) {
		none(q, BN6_SOUND, 0xB9);
		call(q, BN6_RANDOM, 0)->then = random_height;
		Call *c = call(q, NAPALM_SHOT, ahead(he, 1));
		c->r[1] = row(he);
		c->r[4] = 0x13;
		c->r6 = POWER(q->r7);
		c = call(q, MUZZLE, 0);
		c->r[4] = 0xD;
		c->r7 = he + 0x4C;
	}
	if (t >= 5 && (held & BN6_KEY_PAD || t >= 8)) {
		hook_write32(he + 0x4C, 0);
		if (held & BN6_KEY_PAD || !(held & BN6_KEY_B)) ends(q);
		else step(q->r7, 0), hook_write16(q->r7 + 0x10, 0xFFFF);
	}
}

static void magnet(Calls *q, uint32_t he, uint32_t t) {
	if (!t) {
		shows(he, 0xC);
		none(q, COUNTERED, 0xA);
	}
	if (t == 5) {
		Call *c = call(q, MAGNET_BALL, hook_read32(he + PLACE_X) + (uint32_t)(facing(he) * 0x14 * 65536));
		c->r[1] = hook_read32(he + PLACE_Y);
		c->r[2] = 3;
		c->r[4] = 4;
		c->r6 = POWER(q->r7);
		c->r7 = 0;
	}
	if (t == 35) ends(q);
}

static void meddy(Calls *q, uint32_t he, uint32_t t) {
	if (!t) shows(he, 6);
	if (t == 8) {
		Call *c = call(q, MEDDY_CAPSULE, ahead(he, 3));
		c->r[1] = row(he);
		c->r[3] = c->r6 = POWER(q->r7);
		none(q, BN6_SOUND, 0xB2);
	}
	if (t == 20) shows(he, 0);
	if (t == 35) ends(q);
}

static void die_eyes(Calls *q, uint32_t r0, uint32_t r1, uint32_t r5) {
	(void)r1, (void)r5;
	static const uint8_t eyes[16] = { 1, 1, 2, 2, 2, 3, 3, 3, 3, 4, 4, 4, 5, 5, 6, 6 };   /* (as often as BN5 rolls each) */
	q->call[q->at].r[4] |= eyes[r0 & 15];
}

static void number(Calls *q, uint32_t he, uint32_t t) {
	if (!t) shows(he, 6);
	if (t == 6) {
		none(q, BN6_SOUND, 0xB2);
		call(q, BN6_RANDOM, 0)->then = die_eyes;
		Call *c = call(q, NUMBER_DICE, 0x00030028);
		c->r[1] = hook_read32(he + PLACE_X);
		c->r[2] = hook_read32(he + PLACE_Y);
		c->r[3] = 0x180000;
		c->r[4] = (ahead(he, 3) & 0xFF) << 16 | row(he) << 24;
		c->r6 = POWER(q->r7);
		c->r7 = 0;
	}
	if (t == 22) shows(he, 0);
	if (t == 52) ends(q);
}

/* (BN5's first spawned object after the one running: r5 it, or none) */
static void axe_made(Calls *q, uint32_t r0, uint32_t r1, uint32_t r5) {
	(void)r0, (void)r1;
	const uint32_t he = q->r5;
	if (!r5 || r5 == he) return;
	hook_write32(r5 + PLACE_X, hook_read32(he + PLACE_X));
	hook_write32(r5 + PLACE_Y, hook_read32(he + PLACE_Y));
	hook_write8(r5 + 0xE, hook_read8(q->r7 + 2));
	hook_write32(r5 + 0x2C, POWER(q->r7));
	hook_write8(r5 + BN6_T1_ALLIANCE, hook_read8(he + BN6_T1_ALLIANCE));
	hook_write8(r5 + BN6_T1_FLIP, hook_read8(he + BN6_T1_FLIP));
}

#define AXE_TYPE 0xB4   /* BN5's third kind's, none of its Navis' or chips' moved ones */
static void tomahawk(Calls *q, uint32_t he, uint32_t t) {
	if (!t) {
		shows(he, 0xC);
		call(q, XV_SPAWN_3, AXE_TYPE)->then = axe_made;
	}
	if (t == 10) shows(he, 0);
	if (t == 40) ends(q);
}

/* the panel before the first foe ahead he can come up at, false none */
static bool toad_at(uint32_t he, int *x, int *y) {
	const int dir = facing(he);
	for (*x = (int)hook_read8(he + 0x14) + dir; on_field(*x); *x += dir)
		for (*y = 1; *y <= 3; ++*y)
			if (foe_at(he, *x, *y) && (flags_of(*x - dir, *y) & (STANDS | ANYONE)) == STANDS) { *x -= dir; return true; }
	return false;
}

static void splash(Calls *q, uint32_t he) {
	Call *c = call(q, EFFECT, 0);
	for (uint32_t i = 0; i < 3; ++i) c->r[1 + i] = hook_read32(he + PLACE_X + 4 * i);
	c->r[4] = 0xA1;   /* (BN5's 0x5D) */
}

static void toad_stays(Calls *q, uint32_t r0, uint32_t r1, uint32_t r5) {
	(void)r1, (void)r5;
	if (r0) return;
	q->n = q->at;   /* (held to his panel: nothing) */
	step(q->r7, 6);
}

/* under at his own panel, up before a foe, a blow, and back */
static void toad(Calls *q, uint32_t he, uint32_t t) {
	enum { SINKS, UNDER, RISES, STRIKES, LOWERS, BACK, DONE };
	const uint32_t r7 = q->r7;
	int x, y;
	switch (STEP(r7)) {
	case SINKS:
		if (!t) {
			none(q, STATE_SET, 0x01000000);
			call(q, ROOTED, 0)->then = toad_stays;
			none(q, BN6_FLAG_SET, 0x40);
			none(q, BN6_ANIM_SET, 4);
		}
		if (t < 4) return;
		splash(q, he);
		hook_write8(he + 0x14, (uint8_t)column(he));
		hook_write8(he + 0x15, (uint8_t)row(he));
		call(q, PANEL_LEFT, column(he))->r[1] = row(he);
		hook_write16(he + BN6_T1_PANEL_X, 0);
		none(q, TO_PLACE, 0);
		none(q, COLL_MOVES, 0);
		none(q, COLL_OFF, 0);
		none(q, BN6_SOUND, 0xE2);
		step(r7, UNDER);
		return;
	case UNDER:
		if (t < 30) return;
		none(q, COLL_ON, 1);
		if (!toad_at(he, &x, &y)) { step(r7, BACK); return; }
		hook_write8(he + BN6_T1_PANEL_X, (uint8_t)x);
		hook_write8(he + BN6_T1_PANEL_Y, (uint8_t)y);
		none(q, TO_PLACE, 0);
		none(q, COLL_MOVES, 0);
		none(q, BN6_ANIM_SET, OWN(0x12));
		none(q, BN6_FLAG_SET, BN6_FLAG_ACTING);
		none(q, BN6_SOUND, 0xE1);
		step(r7, RISES);
		return;
	case RISES:
		if (!t) splash(q, he);
		hook_write32(he + PLACE_UP, t < 2 ? (t + 1) * 0x80000 : 0);
		if (t < 2) return;
		none(q, BN6_ANIM_SET, OWN(0x13));
		none(q, COUNTERED, 0x3C);
		step(r7, STRIKES);
		return;
	case STRIKES:
		if (t == 7) {
			Call *c = call(q, PANEL_HIT, ahead(he, 1));
			c->r[1] = row(he);
			c->r[2] = 2;
			c->r[3] = 0x100000;
			c->r[4] = 0x04050201;
			c->r6 = POWER(r7);
			c->r7 = 3;
		}
		if (t == 17) {
			none(q, BN6_ANIM_SET, 4);
			step(r7, LOWERS);
		}
		return;
	case LOWERS:
		if (t >= 4) step(r7, BACK);
		return;
	case BACK:
		if (!t) {
			hook_write16(he + BN6_T1_PANEL_X, hook_read16(he + 0x14));
			call(q, PANEL_BACK, column(he))->r[1] = row(he);
			none(q, TO_PLACE, 0);
			none(q, COLL_MOVES, 0);
			none(q, BN6_ANIM_SET, 3);
		}
		if (t >= 4) step(r7, DONE);
		return;
	default:
		if (!t) {
			none(q, BN6_FLAG_CLEAR, 0x40);
			none(q, BN6_ANIM_SET, 0);
		}
		if (t < 20) return;
		none(q, STATE_CLEAR, 0x01000000);
		ends(q);
	}
}

/* ---- the three whose own code is there whole ---- */

static void colonel_aims(Calls *q, uint32_t r0, uint32_t r1, uint32_t r5) {
	(void)r5;
	hook_write8(q->r7 + 0x16, (uint8_t)r0);
	hook_write8(q->r7 + 0x17, (uint8_t)r1);
}
/* (an animation BN5's code set, at his body's number for it) */
static void renumbered(Calls *q, uint32_t r0, uint32_t r1, uint32_t r5) {
	(void)r0, (void)r1, (void)r5;
	const uint8_t a = hook_read8(q->r5 + BN6_T1_ANIM);
	if (a >= 0x10 && a < 0x18) shows(q->r5, OWN(a));
}
static void whole(Calls *q, uint32_t he, int navi) {
	(void)he;
	if (navi == COLONEL && !hook_read16(q->r7)) call(q, COLONEL_FINDS, 0)->then = colonel_aims;
	call(q, navi == COLONEL ? COLONEL_CUT : navi == SHADOW ? SHADOW_STAR : KNIGHT_BALL, 0)->then = renumbered;
}

/* (the family's first hook: r5 he, r7 his attack) */
static HookAct begun(HookRegs *r, void *user) {
	(void)user;
	Calls *q = &queues[hook_slot()][ATTACK];
	const uint32_t he = r->r[5], r7 = r->r[7];
	q->n = q->at = 0;
	q->r5 = he;
	q->r7 = r7;
	if (who == COLONEL || who == SHADOW || who == KNIGHT) { whole(q, he, who); return HOOK_CONTINUE; }
	const uint32_t t = TIME(r7);
	const uint8_t was = STEP(r7);
	if (who == GYRO && hook_read8(r7 + 3) == GATLING) gyro_gatling(q, he, t);
	else if (who == GYRO) gyro(q, he, t);
	else if (who == NAPALM) napalm(q, he, t);
	else if (who == MAGNET) magnet(q, he, t);
	else if (who == MEDDY) meddy(q, he, t);
	else if (who == NUMBER) number(q, he, t);
	else if (who == TOMAHAWK) tomahawk(q, he, t);
	else if (who == TOAD) toad(q, he, t);
	else none(q, BN6_EXIT_ATTACK, 0);
	if (STEP(r7) == was) hook_write16(r7 + 0x10, (uint16_t)(TIME(r7) + 1));
	return HOOK_CONTINUE;
}

/* ---- TomahawkMan's axe: along his row, over to another, and back (BN5's 0x02219678) ---- */

enum { AXE_STATE = 8, AXE_ROW = 4, AXE_WAY = 5, AXE_VX = 0x40, AXE_VY = 0x44, AXE_OUT = 0, AXE_OVER, AXE_BACK };
#define AXE_FAST 0x40000   /* four pixels a frame, */
#define AXE_OVER_FAST 0x28000   /* ... and two and a half from row to row */
static uint32_t axe_number;     /* its sprite's in list 4 */

static void axe_alive(Calls *q, uint32_t r0, uint32_t r1, uint32_t r5) {
	(void)r1, (void)r5;
	if (r0) return;
	q->n = q->at;
	none(q, OBJECT_ENDS, 0);
}

static void axe_begins(Calls *q, uint32_t o) {
	hook_write16(o + 0x3E, 0x10);
	hook_write32(o + AXE_VX, (uint32_t)(facing(o) * AXE_FAST));
	hook_write32(o + AXE_VY, 0);
	hook_write8(o + AXE_WAY, AXE_OUT);
	hook_write8(o, hook_read8(o) | BN6_OBJECT_SHOWN);
	hook_write16(o + BN6_T1_ANIM, 0);
	none(q, TO_PANEL, 0);
	Call *c = call(q, LOAD_SPRITE, 0x80);
	c->r[1] = 4 * 4;
	c->r[2] = axe_number;
	none(q, SPRITE_FIRST, 0);
	none(q, SPRITE_FRAME, 0);
	none(q, SPRITE_UPDATE, 0);
	none(q, SPRITE_SHADOW, 0);
	none(q, PALETTE_SIDE, 0);
	after(q, PALETTE_SET);
	call(q, COLL_NEW, 0)->then = axe_alive;
	after(q, COLL_SET);
	c = &q->call[q->n - 1];
	c->r[1] = 7;
	c->r[2] = 5;
	c->r[3] = 3;
	none(q, COLL_FLINCH, 0xFF);
	none(q, COLL_POWER, 0);
	none(q, BN6_SOUND, sound_axe);
	none(q, OBJECT_DRAWS, 0);
	hook_write32(o + AXE_STATE, 4);
}

static void axe_gone(Calls *q) {
	none(q, COLL_OFF, 0);
	hook_write8(q->r5 + AXE_STATE, 8);
	none(q, OBJECT_DRAWS, 0);
}

/* as it is over a panel's middle: on, over to another row, or back */
static void axe_turns(uint32_t o) {
	const int vx = (int)hook_read32(o + AXE_VX), x = (int)column(o), y = (int)row(o), from = hook_read8(o + AXE_ROW);
	const bool last = x == (vx > 0 ? BN6_FIELD_COLUMNS_LAST : 1);
	const uint8_t way = hook_read8(o + AXE_WAY);
	if (way == AXE_OUT && from == 2) {
		if (!last && !foe_at(o, x, y)) return;
		hook_write32(o + AXE_VX, (uint32_t)-vx);
		hook_write8(o + AXE_WAY, AXE_BACK);
	} else if (way == AXE_OUT) {
		if (!last && !foe_at(o, x, 1) && !foe_at(o, x, 2) && !foe_at(o, x, 3)) return;
		hook_write32(o + AXE_VX, 0);
		hook_write32(o + AXE_VY, (uint32_t)(y == 1 ? AXE_OVER_FAST : -AXE_OVER_FAST));
		hook_write8(o + AXE_WAY, AXE_OVER);
	} else if (way == AXE_OVER && y == (from == 3 ? 1 : 3)) {
		hook_write32(o + AXE_VX, (uint32_t)(-facing(o) * AXE_FAST));
		hook_write32(o + AXE_VY, 0);
		hook_write8(o + AXE_WAY, AXE_BACK);
	}
}

static void axe_moves(Calls *q, uint32_t r0, uint32_t r1, uint32_t r5) {
	(void)r1, (void)r5;
	const uint32_t o = q->r5;
	if (!r0) {
		const int32_t vx = (int32_t)hook_read32(o + AXE_VX), vy = (int32_t)hook_read32(o + AXE_VY);
		const int32_t x = (int32_t)hook_read32(o + PLACE_X) + vx, y = (int32_t)hook_read32(o + PLACE_Y) + vy;
		if (!hook_read8(o + AXE_ROW)) hook_write8(o + AXE_ROW, (uint8_t)row(o));
		hook_write32(o + PLACE_X, (uint32_t)x);
		hook_write32(o + PLACE_Y, (uint32_t)y);
		/* (a panel's middle 40 pixels from the next's and 24 from the next row's, the first's at -100 and 4) */
		const int cx = 40 * (int)column(o) - 140, cy = 24 * (int)row(o) - 20;
		const int at = vx ? x / 65536 : y / 65536, mid = vx ? cx : cy, by = (vx ? vx : vy) / 65536;
		if (by > 0 ? at >= mid && at - by < mid : at <= mid && at - by > mid) {
			if (!vx) hook_write32(o + PLACE_Y, (uint32_t)(cy * 65536));
			axe_turns(o);
		}
		if (x / 65536 > 140 || x / 65536 < -140) { axe_gone(q); return; }
		none(q, TO_PANEL, 0);
		none(q, COLL_MOVES, 0);
		if (hook_read32(hook_read32(o + BN6_T1_COLLISION) + BN6_COLL_HITS_WORD)) none(q, COLL_OFF, 0);
	}
	none(q, COLL_POWER, 0);
	none(q, OBJECT_DRAWS, 0);
}

static void axe_over(Calls *q, uint32_t r0, uint32_t r1, uint32_t r5) {
	(void)r1, (void)r5;
	if (r0) axe_gone(q);
	else call(q, TIME_STOPS, 0)->then = axe_moves;
}

static HookAct axe(HookRegs *r, void *user) {
	(void)user;
	Calls *q = &queues[hook_slot()][AXE];
	const uint32_t o = r->r[5];
	q->n = q->at = 0;
	q->r5 = o;
	q->r7 = r->r[7];
	const uint8_t state = hook_read8(o + AXE_STATE);
	if (!state) axe_begins(q, o);
	else if (state == 4) {
		none(q, COLL_TAKE, 0);
		none(q, COLL_HIT, 0);
		call(q, FIGHT_OVER, 0)->then = axe_over;
	} else none(q, OBJECT_ENDS, 0);
	return HOOK_CONTINUE;
}

/* ---- what a button does ---- */

#define CODE_AT    FREE_NAVI_POWERS5
#define ATTACK_AT  CODE_AT
#define AXE_AT     (CODE_AT + 0x10u)
#define BUTTONS_AT (CODE_AT + 0x20u)   /* ... four, two words each */
#define SPRITE_AT  (CODE_AT + 0x40u)

enum { ON_B, ON_HELD_B, ON_LEFT, ON_CHIPS, BUTTONS };
#define ID(button) (0xDCu + (button))   /* its power attack, past the Souls' and before BN4's own (soul_room.h) */
_Static_assert(ID(BUTTONS) <= SOUL_POWER_BN4_MORE, "the four powers before BN4's");

static uint16_t power_of(uint32_t he, int navi) {
	uint32_t a = hook_read8(BN6_BATTLE_NAVI + (hook_read8(he + BN6_T1_ALLIANCE) & 1u) * BN6_BATTLE_NAVI_SIZE + BN6_NS_ATTACK);
	return powers[navi].power[a > 6 ? 6 : a];
}

static HookAct plain_shot(HookRegs *r, int button) {
	r->lr = (BUTTONS_AT + 8 * (uint32_t)button + 4) | 1;
	r->r[12] = hook_read32(SOULS_POWERS) | 1;   /* (BN6's own, and back to whoever asked) */
	return HOOK_JUMP;
}

/* (a power attack's whole routine: r5 he, r7 his attack's variables, its family r0) */
static HookAct set_up(HookRegs *r, void *user) {
	const uint32_t he = r->r[5], r7 = r->r[7];
	const int button = (int)(uintptr_t)user;
	if (button == ON_CHIPS || !who) return HOOK_CONTINUE;
	if (button == ON_B && who != NAPALM && (who != GYRO || flags_of((int)column(he), (int)row(he)) & STANDS)) return plain_shot(r, button);
	hook_write8(r7 + 2, 0);
	hook_write8(r7 + 3, 0);
	hook_write16(r7 + 6, 0);
	hook_write16(r7 + 8, power_of(he, who));
	hook_write16(r7 + 0xA, powers[who].flags);
	hook_write32(r7 + 0xC, 0);
	hook_write16(r7 + 0x10, 0);
	r->r[0] = family;
	if (button == ON_LEFT) {   /* ShadowMan's decoy, as his Soul's */
		hook_write8(r7 + 3, 1);
		hook_write8(r7 + 5, 0x32);
		hook_write16(r7 + 0x10, 0x1E);
		r->r[0] = 0xC4;
	} else if (who == SEARCH) r->r[0] = 0xCD;   /* (the scope gun, his Soul's too) */
	else if (who == GYRO && button == ON_B) {
		hook_write8(r7 + 3, GATLING);
		hook_write16(r7 + 8, (uint16_t)(hook_read8(BN6_BATTLE_NAVI + BN6_NS_ATTACK) + 1));
	} else if (who == MAGNET) {
		hook_write8(r7 + 2, 3);
		hook_write32(r7 + 0x2C, 0);
	} else if (who == COLONEL) {
		hook_write16(r7 + 0x18, 0);
		hook_write32(r7 + 0x30, 1);
	} else if (who == SHADOW) {
		hook_write8(r7 + 3, 1);
		hook_write8(r7 + 0x12, 1);
	} else if (who == KNIGHT) {
		hook_write8(r7 + 3, 1);
		hook_write32(r7 + 0x28, hook_read32(he + 0x50));
		hook_write32(r7 + 0x30, 0);
		hook_write32(r7 + 0xC, 0x010C);
	}
	return HOOK_CONTINUE;
}

bool navi_powers5_is(uint32_t he) { return who && !(hook_read8(he + BN6_T1_ALLIANCE) & 1) && !hook_read8(BN6_BATTLE_NAVI + BN6_NAVI_FORM); }

/* (r0 what his element adds to his palette's number: nothing, his body being one of his own colours) */
static HookAct own_colours(HookRegs *r, void *user) {
	(void)user;
	if (navi_powers5_is(r->r[5])) r->r[0] = 0;
	return HOOK_CONTINUE;
}

/* (r5 a player about to be made who its side's NaviStats say) */
static void stats_of(void) {
	const Powers *p = &powers[who];
	static const struct { uint8_t bit, at; } has[] = { { ARMOR, BN6_NS_SUPER_ARMOR }, { FLOATS, BN6_NS_FLOAT_SHOE }, { AIR, BN6_NS_AIR_SHOE }, { UNDERSHIRT, BN6_NS_UNDER_SHIRT } };
	const uint8_t left = hook_read8(BN6_BATTLE_NAVI + BN6_NS_LEFT);
	if (who == PROTO) {
		const uint32_t at = BN6_PLAYED_NAVIS + BN6_PLAYED_NAVI_SIZE * PROTO_ROW;
		hook_write8(BN6_BATTLE_NAVI + BN6_NS_CHARGED, hook_read8(at + BN6_PLAYED_CHARGED));
		hook_write8(BN6_BATTLE_NAVI + BN6_NS_CHIPS, hook_read8(at + BN6_PLAYED_CHIPS));
		if (left == 0xFF) hook_write8(BN6_BATTLE_NAVI + BN6_NS_LEFT, hook_read8(at + BN6_PLAYED_LEFT));
		return;
	}
	if (who == NAPALM || who == GYRO) hook_write8(BN6_BATTLE_NAVI + BN6_NS_PLAIN, ID(ON_B));
	hook_write8(BN6_BATTLE_NAVI + BN6_NS_CHARGED, p->times ? ID(ON_HELD_B) : 0xFF);
	hook_write8(BN6_BATTLE_NAVI + BN6_NS_CHIPS, p->chips ? ID(ON_CHIPS) : 0xFF);
	hook_write8(BN6_BATTLE_NAVI + BN6_NS_ELEMENT, p->element);
	/* (a program's on B and back stays) */
	if (who == SHADOW && left == 0xFF) hook_write8(BN6_BATTLE_NAVI + BN6_NS_LEFT, ID(ON_LEFT));
	for (size_t i = 0; i < sizeof has / sizeof *has; ++i)
		if (p->has & has[i].bit) hook_write8(BN6_BATTLE_NAVI + has[i].at, 1);
}

void navi_powers5_made(void) {
	if (who) stats_of();
}


bool navi_powers5_used(uint32_t he, int id) { return navi_powers5_is(he) && id == ID(ON_CHIPS); }

bool navi_powers5_charges(uint32_t he, int id) {
	return navi_powers5_is(he) && powers[who].chips && id > 0 && !(soulchips_flags(id) & BN6_CHIP_LEFT_ALONE) && !soulkinds_dark(id) && soulkinds_of(id) == powers[who].kind;
}

int navi_powers5_now(void) {
	if (!who || !emu_read32(BN6_BATTLE_PLAYERS)) return 0;
	const int held = emu_read8(BN6_BATTLE_NAVI + BN6_NS_CHARGED), plain = emu_read8(BN6_BATTLE_NAVI + BN6_NS_PLAIN);
	return who == PROTO || held == ID(ON_HELD_B) || plain == ID(ON_B) ? who : 0;
}

/* ---- put in ---- */

/* the axe's picture, as the cartridge has it, at a number of list 4 none has */
static bool axe_sprite(void) {
	const uint8_t *s = rom_ds_axe();
	const uint32_t n = s ? xnavi_sprite_len(s, BN5_DS_AXE_SIZE) : 0;
	const int list = xvirus_list_slot(4);
	uint32_t k = XV_LIST_MAX;
	while (list >= 0 && --k > 0x80 && xg_taken(XG_LIST + list, k)) {}
	if (!n || list < 0 || k <= 0x80) {
		fprintf(stderr, "navi_powers5: TomahawkMan's axe has no picture\n");
		return false;
	}
	emu_write(SPRITE_AT, s, n);
	claims_begin(XV_CLAIMS);
	emu_write32(xvirus_list_entry(4, k), SPRITE_AT);
	claims_end();
	axe_number = k;
	return true;
}
_Static_assert(SPRITE_AT + BN5_DS_AXE_SIZE <= FREE_NAVI_POWERS5_END, "the axe in its room");

/* one of the attack families none has */
static bool family_in(void) {
	if (!xattack_grow()) return false;
	for (int f = XATTACK_CHIPS_END - 1; f >= XATTACK_CHIPS && !family; --f)
		if (emu_read32(xattack_entry(f)) == (XATTACK_STUB | 1) && xattack_set(f, ATTACK_AT | 1)) family = (uint32_t)f;
	return family != 0;
}

static bool code_there(void) {
	static const uint32_t at[] = { GYRO_GATLING, GYRO_TORNADO, NAPALM_SHOT, MUZZLE, MAGNET_BALL, MEDDY_CAPSULE, NUMBER_DICE, COLONEL_CUT, COLONEL_FINDS, SHADOW_STAR, KNIGHT_BALL };
	for (size_t i = 0; i < sizeof at / sizeof *at; ++i)
		if ((emu_read16(at[i]) & 0xFF00) != PUSHES) {
			fprintf(stderr, "navi_powers5: BN5's code is not at %08X: its Navis fight in their Souls\n", (unsigned)at[i]);
			return false;
		}
	for (size_t i = 0; i < sizeof expected / sizeof *expected; ++i)
		if ((rom_u16(expected[i] - BUS) & 0xFE00) != 0xB400) return false;
	return true;
}

static bool install(void) {
	if (!R.data || !emu_ready() || !navi_played_hooked() || !XR[XROM_BN5_DS_US].data || emu_read32(BN6_POWER_ATTACKS_REF) != SOULS_POWERS || !code_there()) return false;
	const uint32_t moved = xvirus_dispatch_moved_at(3, AXE_TYPE);
	if (emu_read32(moved) != (XV_STUB_NONE | 1)) return false;
	sound_tornado = (uint32_t)xsong_install_sound(XROM_BN5_DS_US, 0x103, -1);
	sound_axe = (uint32_t)xsong_install_sound(XROM_BN5_DS_US, 0x109, -1);
	static const uint16_t runs[] = {
		0xB5D0,           /* push {r4,r6,r7,lr} */
		0x46C0, 0x46C0,   /* nop; nop: begun or axe, next_call */
		0xBDD0,           /* pop {r4,r6,r7,pc} */
	};
	uint8_t out[0x40] = { 0 };
	for (size_t i = 0; i < 4; ++i) put16(out + 2 * i, runs[i]), put16(out + 0x10 + 2 * i, runs[i]);
	for (size_t i = 0; i < BUTTONS; ++i) {   /* (called by mov lr, pc, which a bx lr would leave Thumb by) */
		put16(out + 0x20 + 8 * i, 0xB500);   /* push {lr} */
		put16(out + 0x22 + 8 * i, 0x46C0);   /* nop: set_up */
		put16(out + 0x24 + 8 * i, 0xBD00);   /* pop {pc} */
	}
	claims_begin(CLAIMS);
	emu_write(CODE_AT, out, sizeof out);
	bool ok = axe_sprite() && family_in() && emu_hook(ATTACK_AT + 2, begun, NULL) && emu_hook(ATTACK_AT + 4, next_call, (void *)(uintptr_t)ATTACK) &&
		emu_hook(BN6_ELEMENT_PALETTE, own_colours, NULL) && emu_hook(AXE_AT + 2, axe, NULL) && emu_hook(AXE_AT + 4, next_call, (void *)(uintptr_t)AXE);
	for (uintptr_t i = 0; ok && i < BUTTONS; ++i) ok = emu_hook(BUTTONS_AT + 8 * (uint32_t)i + 2, set_up, (void *)i);
	claims_end();
	if (!ok) return false;
	claims_begin(XV_CLAIMS);
	emu_write32(moved, AXE_AT | 1);
	claims_end();
	claims_begin(SOULPOWER_CLAIMS);
	for (uint32_t i = 0; i < BUTTONS; ++i) emu_write32(SOULS_POWERS + 4 * ID(i), (BUTTONS_AT + 8 * i) | 1);
	claims_end();
	for (int c = 0; c < HOOK_CORES; ++c) {
		queues[c][ATTACK].next = ATTACK_AT + 4;
		queues[c][AXE].next = AXE_AT + 4;
	}
	return true;
}

bool navi_powers5_there(void) {
	static int done;   /* (0 not tried, 1 in, -1 refused) */
	if (!done && !emu_ready()) return false;   /* (asked before the game runs: again once it does) */
	if (!done) done = install() ? 1 : -1;
	return done > 0;
}

bool navi_powers5(int navi) {
	who = navi > 0 && navi <= NAVI_POWERS5_LAST && navi_powers5_there() ? navi : 0;
	if (who && who != PROTO) {   /* (his charge times, BN5's, to the two that are held) */
		const uint8_t *times = XR[XROM_BN5_DS_US].data + (BN5_CHARGE_TIMES - BUS);
		claims_begin(SOULPOWER_CLAIMS);
		emu_write(SOULS_CHARGES + BN6_CHARGE_ROW * ID(ON_HELD_B), times + BN6_CHARGE_ROW * powers[who].times, BN6_CHARGE_ROW);
		emu_write(SOULS_CHARGES + BN6_CHARGE_ROW * ID(ON_CHIPS), times + BN6_CHARGE_ROW * powers[who].chips, BN6_CHARGE_ROW);
		claims_end();
	}
	return who == navi;
}
