/* stage_buddy.h */
#include "stage_buddy.h"

#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

#include "area_parts.h"
#include "buddy_field.h"
#include "custom_hero.h"
#include "custom_mate.h"
#include "devtools.h"
#include "dive_link.h"
#include "director_state.h"
#include "guardians.h"
#include "lab_battle.h"
#include "lib_body.h"
#include "lib_mode.h"
#include "liberation_team.h"
#include "rival_field.h"
#include "run.h"
#include "talk.h"
#include "weekly.h"

#define FROM_LAYER 2
#define ONE_IN     4     /* layers, one with a buddy */
#define SEED_OWN   0xB0DDu
#define ATTACK_MAX 5
#define OWN_DEV    100   /* --dev buddy=101 the first of the player's whose Buddy is on */
#define OWN_PLACE  3     /* custom_mate_body's place, the Liberation's team's last: none of it is out on such a layer */

static Buddy with;   /* who is along, by `navi` or `own`; 0 both, none */
static bool met;     /* ... and his words said */

#ifndef __PSP__
static uint32_t next(uint32_t *r) { return (*r = *r * 1103515245u + 12345u) >> 16; }

/* whoever has a body to stand in: BN6's five, with BN5's ROM its twelve, and those of the player's whose Buddy is on, but the one who dives
 * (none in a run that is the same for everybody) */
static Buddy whoever(uint32_t *r) {
	Buddy b[LIB_ALLIES + CUSTOM_FOES];
	unsigned n = 0;
	for (int k = 0; k < LIB_ALLIES; ++k) {
		const int a = lib_ally_navi(k);
		if (lib_navi_there(a) && (lib_mate_cross(a) || lib_body_there(a))) b[n++] = (Buddy){ .navi = a };
	}
	uint32_t own[CUSTOM_FOES];
	for (int k = 0, all = weekly_on() ? 0 : custom_hero_buddies(own); k < all; ++k)
		if (own[k] != run.character) b[n++] = (Buddy){ .own = own[k] };
	return n ? b[next(r) % n] : (Buddy){ 0 };
}

/* (the Liberation mode has a team of its own, and a dark layer's battles are its board's) */
static bool has_room(void) { return !dive_link_diving() && run.side_kind == LAYER_NORMAL && !layer.dark && !run_liberation(); }

static Buddy rolled(void) {
	uint32_t r = run.layer_seed ^ SEED_OWN;
	if (!has_room()) return (Buddy){ 0 };
	if (dev.buddy > OWN_DEV) {
		uint32_t own[CUSTOM_FOES];
		return (Buddy){ .own = dev.buddy - OWN_DEV <= custom_hero_buddies(own) ? own[dev.buddy - OWN_DEV - 1] : 0 };
	}
	if (dev.buddy) return (Buddy){ .navi = dev.buddy };
	if (dev.quiet || run.depth < FROM_LAYER || next(&r) % ONE_IN) return (Buddy){ 0 };
	return whoever(&r);
}

/* The layer's own battles and its guardian's. MegaMan's alone: a duel, a tournament's rounds, a Virus Battler's, Real
 * Operation (he fights by himself there), a test battle, one with a custom character for its enemy (one of those at a time has
 * a body and a pad: rival_field.h), and any off the layer */
static bool his_too(void) {
	return D.active && !D.town && !D.duel && !D.battler && !tourney_fighting() && !op_battle_active() && !lab_battle_on() && !rival_field_on();
}

void stage_buddy_begin(void) {
	const int act = (run.depth - 1) % CYCLE_LAYERS / 3, attack = act + 2;
	with = rolled();
	met = false;
	if (!with.navi && !with.own) { buddy_field_set(NULL); return; }
	with.hp = with.own ? lib_custom_hp(act) : lib_navi_hp(with.navi, act);
	with.attack = attack < ATTACK_MAX ? attack : ATTACK_MAX;
	with.tier = act / 2 < 2 ? act / 2 : 2;
	if (!buddy_field_install(his_too) || !buddy_field_set(&with)) with = (Buddy){ 0 };
}

/* (he names himself, as a mod has no line of its own) */
static bool own_says(void) {
	char words[96];
	const int face = custom_mate_body(OWN_PLACE, with.own);
	snprintf(words, sizeof words, "I'm %s!|Let's clear this area together!", custom_mate_name(with.own));
	return face < 0 || talk_start(words, face);
}

void stage_buddy_update(void) {
	if (!(with.navi || with.own) || met || dev.quiet || !area_free()) return;
	if (with.own) { met = own_says(); return; }
	const int g = lib_navi_guardian(with.navi);
	met = talk_start(stage_buddy_words(with.navi), g ? guardian_face(g) : lib_navi_sprite(with.navi));
}
#else
void stage_buddy_begin(void) { with = (Buddy){ 0 }; met = false; }
void stage_buddy_update(void) {}
#endif
