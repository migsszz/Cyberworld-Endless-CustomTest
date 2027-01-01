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
