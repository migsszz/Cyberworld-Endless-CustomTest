/* navi_traits.h. */
#include "navi_traits.h"

#include <stdio.h>

#include "bn6.h"
#include "bn6_link.h"
#include "bn6_navicust.h"
#include "bn6_panels.h"
#include "emu.h"
#include "hook.h"

#define SHIELD_LEFT 0x3B   /* BN6_NAVI_LEFT as Shield's effect sets it (0x0813E698) */
#define LEFT_NONE 0xFF
#define HAND_MOST 8        /* (BN6's own programs' bound, 0x0813E5FC) */
#define LEVEL_MOST 10      /* (the same of the MegaChips and GigaChips) */

static CrossmodTraits now;
static volatile bool on;
static uint32_t rolled;

static void set(uint32_t field, uint8_t v) { hook_write8(BN6_NAVI_STATS + field, v); }

static void add(uint32_t at, int by, int least, int most) {
	int v = (int)hook_read8(at) + by;
	if (by) hook_write8(at, (uint8_t)(v < least ? least : v > most ? most : v));
}

static void bugs(void) {
	const uint32_t none = rolled >> 16 & 0xFF, bad = rolled >> 24;
	static const uint8_t worse[] = { BN6_NS_HP_BUG, BN6_NS_CUST_HP_BUG, BN6_NS_BUSTER_BUG };
	if (none % 3 != 0) set(BN6_NS_BARRIER, 1);
	if (none % 3 != 1) set(BN6_NAVI_NUMBROPN, 1);
	if (none % 3 != 2) for (uint32_t f = BN6_NS_ATTACK; f <= BN6_NS_CHARGE; ++f) set(f, 4);   /* (BusterMAX's, 0x0813E910 on) */
	set(worse[bad % 3], 1);
}

/* (the board's programs and their bugs have run over MegaMan's own stats) */
static HookAct compiled(HookRegs *r, void *user) {
	(void)r, (void)user;
	if (!on) return HOOK_CONTINUE;
	if (now.has & TRAIT_ARMOR) set(BN6_NS_SUPER_ARMOR, 1);
	if (now.has & TRAIT_FLOAT) set(BN6_NS_FLOAT_SHOE, 1);
	if (now.has & TRAIT_AIR) set(BN6_NS_AIR_SHOE, 1);
	if (now.has & TRAIT_SHIRT) set(BN6_NS_UNDER_SHIRT, 1);
	if (now.has & TRAIT_BARRIER) set(BN6_NS_BARRIER, 1);
	/* (a Reflect or an AntiDamage on the board is his choice) */
	if ((now.has & TRAIT_SHIELD) && hook_read8(BN6_NAVI_STATS + BN6_NS_LEFT) == LEFT_NONE) set(BN6_NS_LEFT, SHIELD_LEFT);
	add(BN6_NAVI_STATS + BN6_NS_CUSTOM, now.hand, 1, HAND_MOST);
	add(BN6_NAVI_MEGA_LEVEL, now.mega, 0, LEVEL_MOST);
	add(BN6_NAVI_GIGA_LEVEL, now.giga, 0, LEVEL_MOST);
	if (now.has & TRAIT_BUGS) bugs();
	return HOOK_CONTINUE;
}

void navi_traits_bugs(uint32_t roll) { rolled = roll; }

uint32_t navi_traits_hurt(uint32_t object, uint32_t dealt, uint32_t hp, bool hit) {
	if (!on) return dealt;
	uint32_t coll = hook_read32(object + BN6_T1_COLLISION);
	if (!hit) return (now.has & TRAIT_NO_POISON) && hook_read16(coll + BN6_COLL_POISON) ? 0 : dealt;
	uint32_t more = now.has & TRAIT_TWICE ? dealt : 0;
	for (uint32_t e = 1; e <= 4; ++e)
		if (now.weak >> e & 1) more += hook_read16(coll + BN6_COLL_ELEM_DAMAGES + 2 * e);
	if (more > dealt) more = dealt;
	/* (UnderShirt has been, for what BN6 knew of: the same for the rest) */
	if (dealt < hp && dealt + more >= hp && hook_read8(BN6_BATTLE_NAVI + BN6_NS_UNDER_SHIRT)) return hp - 1;
	return dealt + more;
}

/* ---- an ally's and a foe's ---- */

typedef struct { CrossmodTraits t; volatile bool on; } Other;
static Other ally, foe;

static void other_set(Other *o, const CrossmodTraits *t) {
	o->on = false;
	if (!t) return;
	o->t = *t;
	o->on = true;
}

/* his programs over the stats at `stats` */
static void other_stats(const Other *o, uint32_t stats, void (*put)(uint32_t, uint8_t)) {
	static const struct { unsigned has; uint32_t field; uint8_t v; } programs[] = {
		{ TRAIT_ARMOR, BN6_NS_SUPER_ARMOR, 1 }, { TRAIT_FLOAT, BN6_NS_FLOAT_SHOE, 1 }, { TRAIT_AIR, BN6_NS_AIR_SHOE, 1 }, { TRAIT_SHIRT, BN6_NS_UNDER_SHIRT, 1 },
		{ TRAIT_BARRIER, BN6_NS_BARRIER, 1 }, { TRAIT_SHIELD, BN6_NS_LEFT, SHIELD_LEFT },
		/* (two good bugs and a bad one, the same each time) */
		{ TRAIT_BUGS, BN6_NS_BARRIER, 1 }, { TRAIT_BUGS, BN6_NS_SPEED, 4 }, { TRAIT_BUGS, BN6_NS_HP_BUG, 1 },
	};
	for (size_t i = 0; o->on && i < sizeof programs / sizeof *programs; ++i)
		if (o->t.has & programs[i].has) put(stats + programs[i].field, programs[i].v);
}

/* (what strikes him twice as hard whatever it is, and the HP he begins with, are neither's: his HP is the place's he has) */
static uint32_t other_hurt(const Other *o, uint32_t object, uint32_t dealt, bool hit) {
	if (!o->on) return dealt;
	const uint32_t coll = hook_read32(object + BN6_T1_COLLISION);
	if (!hit) return (o->t.has & TRAIT_NO_POISON) && hook_read16(coll + BN6_COLL_POISON) ? 0 : dealt;
	uint32_t more = 0;
	for (uint32_t e = 1; e <= 4; ++e)
		if (o->t.weak >> e & 1) more += hook_read16(coll + BN6_COLL_ELEM_DAMAGES + 2 * e);
	return dealt + (more > dealt ? dealt : more);
}

void navi_traits_foe_set(const CrossmodTraits *t) { other_set(&foe, t); }
const CrossmodTraits *navi_traits_foe(void) { return foe.on ? &foe.t : NULL; }
void navi_traits_foe_stats(uint32_t stats) { other_stats(&foe, stats, hook_write8); }
uint32_t navi_traits_foe_hurt(uint32_t object, uint32_t dealt, bool hit) { return other_hurt(&foe, object, dealt, hit); }

void navi_traits_ally_set(const CrossmodTraits *t) {
	other_set(&ally, t);
	if (!t) return;
	other_stats(&ally, BN6_NAVI_STATS, emu_write8);
	const int hand = emu_read8(BN6_NAVI_STATS + BN6_NS_CUSTOM) + t->hand;
	if (t->hand) emu_write8(BN6_NAVI_STATS + BN6_NS_CUSTOM, (uint8_t)(hand < 1 ? 1 : hand > HAND_MOST ? HAND_MOST : hand));
}
const CrossmodTraits *navi_traits_ally(void) { return ally.on ? &ally.t : NULL; }
uint32_t navi_traits_ally_hurt(uint32_t object, uint32_t dealt, bool hit) { return other_hurt(&ally, object, dealt, hit); }

const CrossmodTraits *navi_traits(void) { return on ? &now : NULL; }

void navi_traits_set(const CrossmodTraits *t) {
	static bool placed;
	on = false;
	if (!t) return;
	now = *t;
	if (!placed) placed = emu_read16(BN6_NAVICUST_COMPILED) == BN6_NAVICUST_COMPILED_OP && emu_hook(BN6_NAVICUST_COMPILED, compiled, NULL);
	if (!placed) {
		fprintf(stderr, "full: BN6's NaviCust is not where it was: MegaMan's own stats\n");
		return;
	}
	on = true;
}
