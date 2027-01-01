/* buddy_field.h */
#include "buddy_field.h"

#include <stdio.h>
#include <string.h>

#include "arena_team_navi.h"
#include "bn6.h"
#include "bn6_forms.h"
#include "bn6_link.h"
#include "buddy_brain.h"
#include "crossmod_install.h"
#include "emu.h"
#include "hook.h"
#include "lib_body.h"
#include "navi_body.h"
#include "party_field.h"
#include "team_shape.h"

static PartyField field;
static struct { int navi, hp, max, attack; } who;
static bool in;   /* a battle is his too */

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
}

static bool is_him(uint32_t object) { return in && object && object == hook_read32(team_partner_slot(0)); }

bool buddy_field_install(bool (*wanted)(void)) {
	static bool done;
	if (done) return true;
	HookCore *c = hook_main();
	field.brain = buddy_brain;
	field.joined = joined;
	field.wanted = wanted;
	field.n = 1;
	field.spread = true;
	field.quiet = true;
	team_shape_party(hook_main_slot(), true, &field.swapped);
	done = c && party_field_hooks(c, &field) && party_field_aim(c, &field) && arena_team_navi_records(c);
	if (!done) fprintf(stderr, "buddy: a hook found no place\n");
	return done;
}

static bool dress(int navi) {
	CrossmodBody b = { 0 };
	bool ok = lib_body_mate(navi, &b) && crossmod_mate(&b.sprite, is_him);
	fprintf(stderr, "buddy: Navi %02X %s (%d bytes)\n", (unsigned)navi, ok ? "comes along" : "has no body to come in", (int)b.sprite.size);
	navi_body_free(&b);
	return ok;
}

void buddy_field_dress(void) {
	if (who.navi && !dress(who.navi)) { who.navi = 0; field.n = 1; }
}

bool buddy_field_set(int navi, int hp, int max, int attack) {
	in = false;
	field.n = 1;
	who.navi = 0;
	if (!navi || hp <= 0) return false;
	if (!dress(navi)) return false;
	who.navi = navi; who.hp = hp; who.max = max; who.attack = attack;
	field.hp[1] = (uint16_t)hp;
	field.max_hp[1] = (uint16_t)max;
	field.n = 2;
	return true;
}

int buddy_field_hp(void) { return in ? field.seen_hp[0][1] : who.hp; }

void buddy_field_describe(FILE *f) {
	if (!in || field.standing < 2) { fprintf(f, "buddy none\n"); return; }
	uint32_t o = emu_read32(BN6_BATTLE_PLAYERS + BN6_SIDE_PARTNER);
	fprintf(f, "buddy %02X hp %d @%d,%d\n", (unsigned)who.navi, field.seen_hp[0][1], o ? emu_read8(o + BN6_T1_PANEL_X) : 0, o ? emu_read8(o + BN6_T1_PANEL_Y) : 0);
}
