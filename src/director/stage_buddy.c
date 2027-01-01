/* stage_buddy.h */
#include "stage_buddy.h"

#include <stdbool.h>

#include "area_parts.h"
#include "buddy_field.h"
#include "devtools.h"
#include "dive_link.h"
#include "director_state.h"
#include "guardians.h"
#include "lab_battle.h"
#include "lib_body.h"
#include "lib_mode.h"
#include "liberation_team.h"
#include "run.h"
#include "talk.h"

#define FROM_LAYER 2
#define ONE_IN     4     /* layers, one with a buddy */
#define SEED_OWN   0xB0DDu
#define ATTACK_MAX 5

static int with;     /* the Navi along, 0 none */
static bool met;     /* ... and his words said */

#ifndef __PSP__
static uint32_t next(uint32_t *r) { return (*r = *r * 1103515245u + 12345u) >> 16; }

/* whoever has a body to stand in: BN6's five and, with BN5's ROM, its twelve */
static int whoever(uint32_t *r) {
	int navi[LIB_ALLIES], n = 0;
	for (int k = 0; k < LIB_ALLIES; ++k) {
		const int a = lib_ally_navi(k);
		if (lib_navi_there(a) && (lib_mate_cross(a) || lib_body_there(a))) navi[n++] = a;
	}
	return n ? navi[next(r) % (unsigned)n] : 0;
}

/* (the Liberation mode has a team of its own, and a dark layer's battles are its board's) */
static bool has_room(void) { return !dive_link_diving() && run.side_kind == LAYER_NORMAL && !layer.dark && !run_liberation(); }

static int rolled(void) {
	uint32_t r = run.layer_seed ^ SEED_OWN;
	if (!has_room()) return 0;
	if (dev.buddy) return dev.buddy;
	if (dev.quiet || run.depth < FROM_LAYER || next(&r) % ONE_IN) return 0;
	return whoever(&r);
}

/* The layer's own battles and its guardian's. MegaMan's alone: a duel, a tournament's rounds, a Virus Battler's, Real
 * Operation (he fights by himself there), a test battle, and any off the layer */
static bool his_too(void) {
	return D.active && !D.town && !D.duel && !D.battler && !tourney_fighting() && !op_battle_active() && !lab_battle_on();
}

void stage_buddy_begin(void) {
	const int act = (run.depth - 1) % CYCLE_LAYERS / 3, attack = act + 2;
	with = rolled();
	met = false;
	if (!with) { buddy_field_set(0, 0, 0, 0); return; }
	const int hp = lib_navi_hp(with, act);
	if (!buddy_field_install(his_too) || !buddy_field_set(with, hp, hp, attack < ATTACK_MAX ? attack : ATTACK_MAX)) with = 0;
}

void stage_buddy_update(void) {
	if (!with || met || dev.quiet || !area_free()) return;
	const int g = lib_navi_guardian(with);
	met = talk_start(stage_buddy_words(with), g ? guardian_face(g) : lib_navi_sprite(with));
}
#else
void stage_buddy_begin(void) { with = 0; met = false; }
void stage_buddy_update(void) {}
#endif
