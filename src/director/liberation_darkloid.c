/* liberation_state.h: the Darkloid of a dark board as BN5's own where its
 * ROM brought him into BN6's engine (docs/game/liberation/building/stage-4-darkloids.md). */
#include "liberation_state.h"

#include <stdio.h>
#include <stdlib.h>

#include "custom_mate.h"
#include "darkbn6.h"
#include "debug.h"
#include "devtools.h"
#include "director_state.h"
#include "dive_link.h"
#include "encounter.h"
#include "guardians.h"
#include "loot.h"
#include "own_foe.h"
#include "pacing.h"
#include "rival_fight.h"
#include "run.h"
#include "save.h"
#include "weekly.h"
#include "xguardian.h"

#define OWN_ONE_IN 4
#define OWN_PLACE  4   /* (custom_mate_body's place past the team's four) */

int lib_unit_navi(int u) { return u == 0 ? LB.darkloid : LB.b.unit[u].kind == UNIT_MINIBOSS ? LB.navi[u] : 0; }

void lib_navi_dress(int navi) {
	/* (BN5's Darkloid in his own sprite and face, copied in as BN5's
	 * guardians' are: guardian_objs.c) */
	if (guardian_darkloid(navi)) guardian_set_face(navi, xguardian_slot(navi));
}

void lib_own_named(void) {
	LB.own = 0;
	const uint32_t id = weekly_on() || dive_link_diving() ? 0 : own_foe_once_in(run.depth, 0x4C494255u, OWN_ONE_IN);   /* ("LIBU") */
	if (!id || !custom_mate_there(id)) return;
	/* (the miniboss nearest the start, whom a team is the surest to meet) */
	LB.own_unit = 0;
	int near = MAP_W + MAP_H;
	for (int u = 1; u < LB.b.nunits; ++u) {
		const int away = abs(LB.b.unit[u].x - LB.b.start_x) + abs(LB.b.unit[u].y - LB.b.start_y);
		if (!lib_unit_navi(u) || away >= near) continue;
		near = away;
		LB.own_unit = u;
	}
	LB.own_body = custom_mate_body(OWN_PLACE, id);
	if (LB.own_body < 0) return;
	LB.own = id;
	if (emu_debug_on()) fprintf(stderr, "liberation: %s in %s's place, unit %d\n", custom_mate_name(id), guardian(lib_unit_navi(LB.own_unit))->name, LB.own_unit);
}

bool lib_unit_own(int u) { return LB.own && u == LB.own_unit; }

const char *lib_unit_called(int u) { return lib_unit_own(u) ? custom_mate_name(LB.own) : guardian(lib_unit_navi(u))->name; }

NpcBody lib_unit_body(int u, int face) {
	return lib_unit_own(u) ? (NpcBody){ 6, LB.own_body, face, false, false, -1, -1, -1 } : guardian_body(lib_unit_navi(u), face);
}

int lib_unit_face(int u) { return lib_unit_own(u) ? LB.own_body : guardian_face(lib_unit_navi(u)); }

Encounter lib_navi_battle(int u) {
	const int navi = lib_unit_navi(u);
	Encounter own;
	if (lib_unit_own(u) && rival_fight_next(LB.own, LB.hp[u], rival_tier(navi, guardian_darkloid(navi) ? xguardian_version(navi, run.depth) : make_boss(run.depth, run.biome, navi).foes[0].version), &own)) return own;
	if (!guardian_darkloid(navi)) return make_boss(run.depth, run.biome, navi);
	/* (his moved id at the version the act's band takes, his HP held to
	 * the band as BN5's guardians' are: boss.c) */
	int v = xguardian_version(navi, run.depth);
	Encounter e = xguardian_encounter(navi, v);
	emu_battle_hp(xguardian_hp(navi, v), xguardian_hp_fought(navi, v, run.depth));
	if (emu_debug_on()) fprintf(stderr, "liberation: darkloid %d, enemy id %#x, version %d\n", navi, e.foes[0].id, v);
	return e;
}

int lib_prize_script(void) {
	/* (over par he pays zenny, dark win or not) */
	int dark = LB.dark_win && LB.prize < 2 ? D.objs.lib_prize[LIB_PRIZE_DARK] : -1;
	return dark >= 0 ? dark : D.objs.lib_prize[LB.prize];
}

void lib_darkloid_beaten(void) {
	LB.dark_win = darkbn6_power_ran();
	/* (his board is free with him, and two phases under par are its best prize) */
	achievement_earn(AC_LIBERATE);
	if (LB.phase <= LB.b.par - 2) achievement_earn(AC_PAR);
	/* (BN5's own, deleted on his board: the version beaten noted for the Battle Lab, as a guardian's is, boss.c;
	 * lab_navis.h) */
	if (!guardian_darkloid(LB.darkloid) || lib_unit_own(0)) return;
	int v = xguardian_version(LB.darkloid, run.depth);
	if (v < 0 || v >= 8) return;
	profile.lab_navi_versions[LB.darkloid] |= (uint8_t)(1u << v);
	profile_save();
	if (emu_debug_on()) fprintf(stderr, "liberation: darkloid %d deleted at version %d, noted for the Battle Lab\n", LB.darkloid, v);
}

/* His HP on the board by act (0-based), where his battle's version (his
 * attacks) is the act's guardian band's: BN5's own Darkloids' at the
 * missions an act stands for, read in its ROM (BN5_LIB_PTR_UNIT_BATTLES,
 * each mission's Darkloid's battle a V1 of his to mission 5, a V3 from 7:
 * BlizzardMan 400 at mission 1, ShadeMan 600 and CloudMan 700 at 2 and 3,
 * CosmoMan 1000 at 5, ShadeMan 1200, CloudMan 1300 and CosmoMan 1500 at 7
 * to 9), his own held under it (never raised: his battle's max is his
 * own), so a well-built run's three-turn battle takes about two fifths of
 * it: two to three battles, not the guardian band's whole fight three
 * turns at a time (docs/game/liberation/building/board-hp.md, The
 * Darkloid's HP by act) */
static const int16_t board_top[6] = { 500, 500, 700, 1000, 1200, 1500 };

static int board_hp(int own, int depth, bool mini) {
	int act = pacing_act(depth);
	if (pacing_loop(depth) > 0 || act >= 6) return mini ? own / 2 : own;
	int top = board_top[act < 0 ? 0 : act];
	/* (a miniboss's half of it, in whole tens: one battle well played, two at most) */
	if (mini) top = top / 20 * 10;
	return own > top ? top : own;
}

void lib_navi_board_hp(int u, int *hp, int *max) {
	const int navi = lib_unit_navi(u);
	/* (his own HP at the version his battle takes, BN5's or make_boss's,
	 * held to the board's band) */
	int own;
	if (guardian_darkloid(navi)) own = xguardian_hp(navi, xguardian_version(navi, run.depth));
	else {
		Encounter e = make_boss(run.depth, run.biome, navi);
		own = navi_hp(e.foes[0].family, e.foes[0].version);
	}
	*max = board_hp(own, run.depth, u > 0);
	/* (--dev libhp=N: he begins at N, his heal and his battle from the
	 * board's HP seen) */
	*hp = u == 0 && dev.lib_hp > 0 && dev.lib_hp < *max ? dev.lib_hp : *max;
}
