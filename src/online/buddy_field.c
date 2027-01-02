/* buddy_field.h */
#include "buddy_field.h"

#include <stdio.h>
#include <string.h>

#include "arena_team_navi.h"
#include "bn6.h"
#include "bn6_forms.h"
#include "bn6_link.h"
#include "bn6_navis.h"
#include "buddy_brain.h"
#include "crossmod_install.h"
#include "crossmod_kit.h"
#include "custom_hero.h"
#include "emu.h"
#include "hook.h"
#include "lib_body.h"
#include "navi_body.h"
#include "navi_traits.h"
#include "party_field.h"
#include "rival_brain.h"
#include "team_shape.h"

static PartyField field;
static struct { int navi, hp, max, attack, tier; uint32_t own; RivalWay way; } who;   /* (`own` a character of the player's, 0 a Navi of the games') */
static bool in;   /* a battle is his too */

/* (a character of the player's: his charged attack, his shield and what his mod has built in, and no chip in his hand yet) */
static void joined_own(uint32_t at, uint32_t hand) {
	hook_write8(at + BN6_NS_CHARGED, 1);
	hook_write8(at + BN6_NS_CHIPS, 0xFF);
	hook_write8(at + BN6_NS_NAVI, 0);
	navi_traits_foe_stats(at);
	for (uint32_t i = 0; i < BN6_HAND_SIZE; ++i) hook_write8(hand + i, i >= BN6_HAND_CHIPS && i < BN6_HAND_POWERS ? 0xFF : 0);
	rival_brain_begin(&who.way);
}

static uint32_t stats(void) { return arena_team_navi_record_at(0); }

/* his HP under him, as BN6 writes an enemy's: the last of its places that no enemy has */
static void plated(uint32_t he) {
	const uint16_t hp = hook_read16(he + BN6_T1_HP);
	uint32_t free = 0;
	for (uint32_t k = 0; k < BN6_HP_PLATE_COUNT; ++k) {
		const uint32_t p = BN6_HP_PLATES + k * BN6_HP_PLATE_SIZE;
		if (!hook_read8(p)) free = p;
		else if (hook_read32(p + BN6_HP_PLATE_OBJECT) == he) return;
	}
	if (!free || !hp) return;
	for (uint32_t i = 4; i < BN6_HP_PLATE_SIZE; i += 4) hook_write32(free + i, 0);
	hook_write16(free + BN6_HP_PLATE_SHOWN, hp);
	hook_write32(free + BN6_HP_PLATE_OBJECT, he);
	for (uint32_t i = 0; i < 4; ++i) hook_write8(free + BN6_HP_PLATE_WRITTEN + i, 0x0B);
	hook_write8(free, BN6_HP_PLATE_LISTED);
}

static uint16_t keys(uint32_t he, uint32_t tick) {
	plated(he);
	if (!who.own) return buddy_brain(he, tick);
	const uint32_t hand = arena_team_navi_hand(0);
	if (!hand || !hook_read16(he + BN6_T1_HP)) return 0;
	const uint16_t k = rival_brain(he, hand, tick);
	kit_beside_keys(he, k);
	return k;
}

/* his record out of MegaMan's: no program of the NaviCust's, no form, his own buster and HP */
static void joined(void) {
	arena_team_navi_begin();
	uint32_t at = arena_team_navi_record_at(0);
	in = true;
	buddy_brain_begin();
	if (!at) return;
	static const uint8_t none[] = { BN6_NS_BARRIER, BN6_NS_FLOAT_SHOE, BN6_NS_AIR_SHOE, BN6_NS_UNDER_SHIRT, BN6_NS_SUPER_ARMOR, BN6_NS_START_FORM, BN6_NS_BEAST_TURNS,
		BN6_NS_PROCESS_BUG, BN6_NS_PANEL_BUG, BN6_NS_PANEL_CHANGE, BN6_NS_BUSTER_BUG, BN6_NS_BUSTER_LEVEL, BN6_NS_HP_BUG, BN6_NS_EMOTION_BUG, BN6_NAVI_FORM };
	for (unsigned i = 0; i < sizeof none; ++i) hook_write8(at + none[i], 0);
	hook_write8(at + BN6_NS_LEFT, 0xFF);
	hook_write8(at + BN6_NS_ATTACK, (uint8_t)(who.attack - 1));
	hook_write8(at + BN6_NS_SPEED, 0);
	hook_write8(at + BN6_NS_CHARGE, 2);
	hook_write16(at + BN6_NS_BASE_HP, (uint16_t)who.max);
	hook_write16(at + BN6_NS_CUR_HP, (uint16_t)who.hp);
	hook_write16(at + BN6_NS_MAX_HP, (uint16_t)who.max);
	if (who.own) joined_own(at, arena_team_navi_hand(0));
}

static bool is_him(uint32_t object) { return in && object && object == hook_read32(team_partner_slot(0)); }

bool buddy_field_install(bool (*wanted)(void)) {
	static bool done;
	if (done) return true;
	HookCore *c = hook_main();
	field.brain = keys;
	field.joined = joined;
	field.wanted = wanted;
	field.n = 1;
	field.spread = true;
	field.shares = true;
	field.quiet = true;
	team_shape_party(hook_main_slot(), true, &field.swapped);
	done = c && party_field_hooks(c, &field) && party_field_aim(c, &field) && arena_team_navi_records(c);
	if (!done) fprintf(stderr, "buddy: a hook found no place\n");
	return done;
}

bool buddy_field_own(uint32_t object) { return who.own && is_him(object); }

static const CrossmodBeside beside = { is_him, stats };

static bool dress_own(void) {
	HeroRival is;
	crossmod_mate(NULL, NULL);
	navi_traits_foe_set(NULL);
	if (!custom_hero_rival(who.own, who.tier, who.max, &is)) return false;
	kit_beside(&beside);
	navi_traits_foe_set(&is.traits);
	who.way = rival_way(is.charged, is.held, is.element, who.own, 0, who.tier, crossmod_rival_shields(), crossmod_rival_combo());
	rival_way_more(&who.way, is.holds, is.special, (CrossmodCharged)is.moves[CROSSMOD_ON_LEFT]);
	rival_way_boss(&who.way, is.moves, is.nmoves, is.rank.idle);
	return true;
}

static bool dress(void) {
	if (who.own) return dress_own();
	CrossmodBody b = { 0 };
	bool ok = lib_body_mate(who.navi, &b) && crossmod_mate(&b.sprite, is_him);
	fprintf(stderr, "buddy: Navi %02X %s (%d bytes)\n", (unsigned)who.navi, ok ? "comes along" : "has no body to come in", (int)b.sprite.size);
	navi_body_free(&b);
	if (ok) kit_beside(&beside);
	return ok;
}

static void alone(void) {
	if (who.own) { navi_traits_foe_set(NULL); custom_hero_rival(0, 0, 0, NULL); }
	kit_beside(NULL);
	who.navi = 0;
	who.own = 0;
	field.n = 1;
}

void buddy_field_dress(void) {
	if ((who.navi || who.own) && !dress()) alone();
}

bool buddy_field_set(const Buddy *b) {
	in = false;
	alone();
	if (!b || b->hp <= 0 || !(b->navi || b->own)) return false;
	who.navi = b->navi; who.own = b->own; who.hp = who.max = b->hp; who.attack = b->attack; who.tier = b->tier;
	if (!dress()) { alone(); return false; }
	field.hp[1] = field.max_hp[1] = (uint16_t)b->hp;
	field.n = 2;
	return true;
}

int buddy_field_hp(void) { return in ? field.seen_hp[0][1] : who.hp; }

void buddy_field_describe(FILE *f) {
	if (!in || field.standing < 2) { fprintf(f, "buddy none\n"); return; }
	uint32_t o = emu_read32(BN6_BATTLE_PLAYERS + BN6_SIDE_PARTNER);
	char name[16];
	if (who.own) snprintf(name, sizeof name, "own");
	else snprintf(name, sizeof name, "%02X", (unsigned)who.navi);
	fprintf(f, "buddy %s hp %d @%d,%d\n", name, field.seen_hp[0][1], o ? emu_read8(o + BN6_T1_PANEL_X) : 0, o ? emu_read8(o + BN6_T1_PANEL_Y) : 0);
	if (who.own) fprintf(f, "buddykit tier %d shield %d special %d combo %d held %d moves %d element %d\n", who.way.tier, who.way.shield, who.way.special, who.way.combo, who.way.held, rival_brain_moves(), who.way.element);
}
