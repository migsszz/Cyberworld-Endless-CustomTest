/* crossmod_kit.h. His combo and his shield are one attack family of ours: a
 * routine of five instructions, whose two hooks say each frame which of
 * BN6's routines it is to call, one after the other. All that lasts from a
 * frame to the next is in the attack's own variables and in the objects,
 * so that a state has it. */
#include "crossmod_chips.h"
#include "crossmod_kit.h"

#include <stdio.h>
#include <string.h>

#include "bn6.h"
#include "bn6_ai.h"
#include "bn6_attacks.h"
#include "bn6_crossmod.h"
#include "bn6_families.h"
#include "bn6_forms.h"
#include "bn6_link.h"
#include "bn6_navis.h"
#include "bn6_panels.h"
#include "bytes.h"
#include "crossmod_blows.h"
#include "crossmod_hold.h"
#include "crossselect.h"
#include "emu.h"
#include "rom.h"
#include "xattack_grow.h"

#define BUS        0x08000000u
#define WHO        (CROSSSELECT_CUSTOMS + 2)
#define NEXT       (KIT_BEGIN + 2)
#define FOE        (WHO - 1)   /* (crossmod_install.c's rival) */
#define FOE_SHARE  3           /* his combo's blows a third: none of MegaMan's foes takes his whole HP in one */

/* The attack's variables (r7): +3 which, +1 the step he is at, +0x10 its frames */
enum { KIT_IS_COMBO = 1, KIT_IS_SHIELD, KIT_IS_STRIKE };
enum { RAISED = 1, HELD, THROWN, LOWERED };
#define SLASHES    4
#define SLASH_HIT  9          /* the charged slash, as BN6 has SlashCross's: its blade out, */
#define SLASH_FOR  32         /* ... and he stands again */
#define GUARD_LEAST 40        /* the shield up: long enough to throw it after a tap, */
#define GUARD_MOST 60         /* ... and while a button of it is held */
#define GUARD_LOCK 0x14       /* ... frames till the next, half of BN6's own; */
#define THROW_LOCK 0x28       /* ... and after one thrown */
#define GUN_ASKED  3u         /* BN6_AI_FLAGS: his gun's shot or its charged one, kept from B in a step; */
#define ASKED_WITHIN 16       /* B down no longer than this as the one back joins it, */
#define ASKED_FOR  16         /* ... and his shield is still to come so long after */
#define THROW_FROM 4          /* (the B that raised it is not the one that throws it) */
#define THROW_BASE 10         /* its damage each way, 20 at Attack 1, */
#define THROW_RATE 10         /* ... and for each Attack */
#define MARK       0xA5u      /* a wave's third parameter where it is his shield, its second whose, its fourth the column it comes back to */
#define BACK       0x80u      /* ... and that it does */
#define PANEL_W    40
#define UNSEEN     0x5Bu      /* a sword's hit's second parameter: BN6's own slash not drawn, his pictures have it; */
#define UNFLASHED  0x5Au      /* ... and no flash left */
#define COUNTERS   KIT_COUNTERS   /* what each slash counters by: a hit with none never does; BN6's Sword's, WideSword's and LongSword's (+0xA of a chip's record) */
#define LASTS      4          /* its frames where it landed */
#define BREAKS_OFF (BN6_KEY_B | BN6_KEY_PAD)   /* pressed anew, his combo ends there: he walks or shoots */

static CrossmodKit kits[WHO];
static bool in[WHO], placed;
static uint32_t code_at;
static int (*rules_of)(uint32_t), (*looks_of)(uint32_t);

#define CALLS 40
static struct { KitCall call[CALLS]; int n, at; uint32_t r5, r7; } queue[HOOK_CORES];   /* (within a frame alone) */

typedef struct { uint8_t held, left; uint16_t waits; } Asked;
#define BESIDE 2
static struct { Asked of[BESIDE + 1]; } asked[HOOK_CORES];   /* (a side's, and his who is beside MegaMan: the frames B is held, those his shield is still asked for, and those till his special is his again) */

void kit_known(int k, const CrossmodKit *kit) {
	in[k] = kit != NULL;
	if (kit) kits[k] = *kit;
}

static const CrossmodMove *move(int k, int m) { return k >= 0 && in[k] && kits[k].moves[m].anim >= 0 ? &kits[k].moves[m] : NULL; }

/* (an encounter's moves, or a player's character's charged attack and his other two) */
static const CrossmodStrike *strike_at(int k, int i) { return i < CROSSMOD_BOSS && (i || kits[k].nboss) ? kits[k].boss[i] : kits[k].strike; }
static uint32_t sent_at(int k, int i) { return i < CROSSMOD_BOSS && (i || kits[k].nboss) ? kits[k].sent[i] : kits[k].flown; }

const CrossmodKit *kit_of(int k) { return k >= 0 && k < WHO && placed && in[k] ? &kits[k] : NULL; }
int kit_whose(uint32_t he) { return rules_of(he); }

uint8_t kit_left(int k) {
	static const uint8_t powers[] = { [CROSSMOD_ANTIDMG] = BN6_POWER_ANTIDMG, [CROSSMOD_REFLECT] = BN6_POWER_REFLECT, [CROSSMOD_OWN_SPECIAL] = BN6_POWER_SHIELD };
	return kit_shields(k) ? BN6_POWER_SHIELD : kit_of(k) ? powers[kits[k].special] : 0;
}

bool kit_shields(int k) { return placed && move(k, CROSSMOD_MOVE_SHIELD) && kits[k].thrown; }
bool kit_combo(int k) { return placed && move(k, CROSSMOD_MOVE_SABER) && kits[k].slash >= 0; }

static struct { uint8_t move, x, y; } next_of[HOOK_CORES];
void kit_boss_next(int m, int x, int y) { next_of[hook_slot()] = (__typeof__(next_of[0])){ (uint8_t)m, (uint8_t)x, (uint8_t)y }; }

/* which of an encounter's moves an attack is, and the panel it is for, kept in its variables from its first frame on */
#define BOSS_MOVE 4
#define BOSS_X    6
#define BOSS_Y    7

/* the move he is at, as a blow */
static Blow boss_blow(int k, uint32_t r7) {
	if (!hook_read16(r7 + 0x10)) {
		hook_write8(r7 + BOSS_MOVE, next_of[hook_slot()].move);
		hook_write8(r7 + BOSS_X, next_of[hook_slot()].x);
		hook_write8(r7 + BOSS_Y, next_of[hook_slot()].y);
	}
	const int i = hook_read8(r7 + BOSS_MOVE) < kits[k].nboss ? hook_read8(r7 + BOSS_MOVE) : 0;
	return (Blow){ .s = kits[k].boss[i], .k = k, .i = i, .pose = kits[k].moves[CROSSMOD_MOVE_BOSS + i].anim, .held = -1, .foe = k == FOE,
		.x = hook_read8(r7 + BOSS_X), .y = hook_read8(r7 + BOSS_Y) };
}

/* (... or one of his others, by its place in them) */
static Blow other_blow(int k, uint32_t r7) {
	const int i = hook_read8(r7 + BOSS_MOVE);
	return (Blow){ .s = strike_at(k, i), .k = k, .i = i, .pose = kits[k].moves[CROSSMOD_MOVE_BOSS + i].anim, .held = -1, .foe = k == FOE, .power = hook_read16(r7 + 8) };
}

bool kit_strikes(int k) { return k >= 0 && placed && in[k] && kits[k].nboss ? true : placed && move(k, CROSSMOD_MOVE_STRIKE) && kits[k].strike && (kits[k].flown || !(kits[k].strike->flies || kits[k].strike->stays)); }

KitCall *kit_call(uint32_t fn, uint32_t r0) {
	const int s = hook_slot();
	if (queue[s].n < CALLS) ++queue[s].n;
	KitCall *c = &queue[s].call[queue[s].n - 1];
	*c = (KitCall){ .fn = fn, .r = { r0 }, .r7 = queue[s].r7 };
	return c;
}
static void call(uint32_t fn, uint32_t r0) { (void)kit_call(fn, r0); }
static KitCall *called(void) { return &queue[hook_slot()].call[queue[hook_slot()].n - 1]; }

/* +1 or -1, the way he faces */
static int facing(uint32_t he) { return (hook_read8(he + BN6_T1_ALLIANCE) ^ hook_read8(he + BN6_T1_FLIP)) & 1 ? -1 : 1; }

static CrossmodBeside beside;

void kit_beside(const CrossmodBeside *b) { beside = b ? *b : (CrossmodBeside){ 0 }; }
bool kit_has_beside(void) { return beside.is != NULL; }
bool kit_is_beside(uint32_t object) { return beside.is && beside.is(object); }

uint32_t kit_attack_of(uint32_t he) {
	const uint32_t own = kit_is_beside(he) ? beside.stats() : 0;
	const uint32_t a = hook_read8((own ? own : BN6_BATTLE_NAVI + (hook_read8(he + BN6_T1_ALLIANCE) & 1u) * BN6_BATTLE_NAVI_SIZE) + 1) + 1u;
	return a > 5 ? 5 : a;
}

static void stands(uint32_t r7, uint32_t step, uint32_t anim) {
	hook_write8(r7 + 1, (uint8_t)step);
	hook_write16(r7 + 0x10, 0);
	call(BN6_ANIM_SET, anim);
}

/* ---- the combo ---- */

/* what the slash does as it lands: what a WideSword and a LongSword reach together, and the last what a LifeSword does */
static void strikes(int k, uint32_t he, int slash) {
	static const struct { uint8_t kind, rate, plus; } hits[SLASHES] = { { 0, 12, 18 }, { 0, 12, 18 }, { 0, 12, 18 }, { 0x10, 36, 114 } };
	const int x = hook_read8(he + BN6_T1_PANEL_X) + facing(he);
	call(BN6_SOUND, slash == SLASHES - 1 ? 0xCE : 0xB0);
	if (x < 1 || x > BN6_FIELD_COLUMNS_LAST) return;
	call(BN6_SWORD_HIT, (uint32_t)x);
	KitCall *c = called();
	c->r[1] = hook_read8(he + BN6_T1_PANEL_X + 1);
	c->r[2] = BN6_SWORD_ELEMENT;
	c->r[4] = hits[slash].kind | (slash < SLASHES - 1 ? UNFLASHED : UNSEEN) << 8;
	const uint32_t power = hits[slash].plus + hits[slash].rate * kit_attack_of(he);
	c->r6 = (k == FOE ? power / FOE_SHARE : power) | COUNTERS << 16;
}

/* (an opponent's last slash reaches past the ones before it: its panels lit while the third is out, as BN6's enemies light theirs) */
static void warns(uint32_t he, uint32_t t) {
	const int x = hook_read8(he + BN6_T1_PANEL_X) + facing(he);
	if (t & 4 || x < 1 || x > BN6_FIELD_COLUMNS_LAST) return;
	call(BN6_PANELS_LIGHT, (uint32_t)x);
	KitCall *c = called();
	c->r[1] = hook_read8(he + BN6_T1_PANEL_X + 1);
	c->r[2] = BN6_REACH_LIFE;
	c->r[3] = hook_read8(he + BN6_T1_ALLIANCE) | (uint32_t)hook_read8(he + BN6_T1_FLIP) << 8;
}

static void combo(int k, uint32_t he, uint32_t r7) {
	int step = hook_read8(r7 + 1);
	uint32_t t = hook_read16(r7 + 0x10);
	if (!step) {
		call(BN6_ATTACK_STANDS, 0);
		call(BN6_ATTACK_LOCKED, 0);
		call(BN6_FLAG_SET, BN6_FLAG_ACTING);
	}
	const CrossmodMove *m = step && step < SLASHES ? move(k, CROSSMOD_MOVE_SABER + step - 1) : NULL;
	const uint32_t whole = m ? m->next : step ? SLASH_FOR : 0;
	const bool off = step && hook_read16(hook_read32(he + BN6_T1_AI_DATA) + BN6_AI_PRESSED) & BREAKS_OFF;
	if (off || (t >= whole && step == SLASHES)) { call(BN6_EXIT_ATTACK, 0); return; }
	if (t >= whole) {
		m = ++step < SLASHES ? move(k, CROSSMOD_MOVE_SABER + step - 1) : NULL;
		stands(r7, (uint32_t)step, (uint32_t)(m ? m->anim : kits[k].slash));
		t = 0;
	}
	if (t == (m ? m->hit : SLASH_HIT)) strikes(k, he, step - 1);
	if (k == FOE && !kit_has_beside() && step == SLASHES - 1) warns(he, t);
	hook_write16(r7 + 0x10, (uint16_t)(t + 1));
}

/* ---- the shield ---- */

/* (his shield leaves him: BN6's ground wave, its parameters ours) */
static void throws(int k, uint32_t he) {
	const int dir = facing(he), x = hook_read8(he + BN6_T1_PANEL_X);
	call(BN6_SOUND, 0xCE);
	call(BN6_WAVE_SPAWN, (uint32_t)(x + dir));
	KitCall *c = called();
	c->r[1] = hook_read8(he + BN6_T1_PANEL_X + 1);
	c->r[4] = BN6_WAVE_KIND_FAST | (uint32_t)k << 8 | MARK << 16 | (uint32_t)x << 24;
	c->r6 = THROW_BASE + THROW_RATE * kit_attack_of(he);
}

/* (what struck him while it is up, 0 nothing) */
static uint32_t struck_by(uint32_t he) {
	const uint32_t coll = hook_read32(he + BN6_T1_COLLISION);
	return hook_read8(coll + 3) >> (hook_read8(he + BN6_T1_FLIP) & 7) & 1 ? hook_read32(coll + BN6_COLL_HITS_WORD) : 0;
}

/* the shield up for `up` frames, `t` of them in this step: the step after this frame's keys */
static uint32_t shield_next(int k, uint32_t he, uint32_t step, uint32_t t, uint32_t up) {
	const uint32_t ai = hook_read32(he + BN6_T1_AI_DATA), back = facing(he) > 0 ? BN6_KEY_LEFT : BN6_KEY_RIGHT;
	const uint32_t held = hook_read16(ai + BN6_AI_HELD), pressed = hook_read16(ai + BN6_AI_PRESSED);
	if (up >= THROW_FROM && pressed & BN6_KEY_B) return THROWN;   /* (as it goes down too) */
	if (step > HELD) return step;
	if (up >= GUARD_MOST || (up >= GUARD_LEAST && !(held & (BN6_KEY_B | back)))) return LOWERED;
	return step == RAISED && t >= kits[k].moves[CROSSMOD_MOVE_SHIELD].time ? HELD : step;
}

static void shield(int k, uint32_t he, uint32_t r7) {
	static const uint8_t shows[] = { [RAISED] = CROSSMOD_MOVE_SHIELD, [HELD] = CROSSMOD_MOVE_SHIELD_HELD, [THROWN] = CROSSMOD_MOVE_SHIELD_THROWN, [LOWERED] = CROSSMOD_MOVE_SHIELD_LOWERED };
	uint32_t step = hook_read8(r7 + 1), t = hook_read16(r7 + 0x10), up = hook_read16(r7 + 0x12);
	const CrossmodMove *lowered = &kits[k].moves[CROSSMOD_MOVE_SHIELD_LOWERED], *thrown = &kits[k].moves[CROSSMOD_MOVE_SHIELD_THROWN];
	if (!step) {
		call(BN6_FLAG_SET, BN6_FLAG_GUARD);
		call(BN6_FLAG_SET, BN6_FLAG_ACTING);
		stands(r7, step = RAISED, (uint32_t)kits[k].moves[CROSSMOD_MOVE_SHIELD].anim);
		hook_write8(r7 + 5, GUARD_LOCK);
		t = up = 0;
	} else if (step <= HELD || (step == LOWERED && t < lowered->hit)) {
		const uint32_t struck = struck_by(he), next = shield_next(k, he, step, t, up);
		if (struck & BN6_STRUCK_BROKEN) {
			call(BN6_FLAG_CLEAR, BN6_FLAG_GUARD);
			call(BN6_EXIT_ATTACK, 0);
			return;
		}
		if (struck) call(BN6_SOUND, 0xC5);
		if (next == THROWN) {
			call(BN6_FLAG_CLEAR, BN6_FLAG_GUARD);
			hook_write8(r7 + 5, THROW_LOCK);
		}
		if (next != step) {
			stands(r7, step = next, (uint32_t)kits[k].moves[shows[next]].anim);
			t = 0;
		}
	}
	if (step == THROWN && t == thrown->hit) throws(k, he);
	if (step == LOWERED && t == lowered->hit) call(BN6_FLAG_CLEAR, BN6_FLAG_GUARD);
	if ((step == THROWN && t >= thrown->time) || (step == LOWERED && t >= lowered->time)) { call(BN6_EXIT_ATTACK, 0); return; }
	hook_write16(r7 + 0x10, (uint16_t)(t + 1));
	hook_write16(r7 + 0x12, (uint16_t)(up + 1));
}

void kit_calls(const HookRegs *r) {
	const int s = hook_slot();
	queue[s].n = queue[s].at = 0;
	queue[s].r5 = r->r[5];
	queue[s].r7 = r->r[7];
}

/* (the family's first hook: r5 he, r7 his attack) */
static HookAct begun(HookRegs *r, void *user) {
	(void)user;
	const int k = rules_of(r->r[5]);
	kit_calls(r);
	const uint8_t which = hook_read8(r->r[7] + 3);
	if (which == KIT_IS_COMBO && kit_combo(k)) combo(k, r->r[5], r->r[7]);
	else if (which == KIT_IS_SHIELD && kit_shields(k)) shield(k, r->r[5], r->r[7]);
	else if (which == KIT_IS_STRIKE && kit_of(k) && !kits[k].nboss && hook_read8(r->r[7] + BOSS_MOVE) && hook_read8(r->r[7] + BOSS_MOVE) < CROSSMOD_ONS && strike_at(k, hook_read8(r->r[7] + BOSS_MOVE))) {
		const Blow b = other_blow(k, r->r[7]);
		blows_step(&b, r->r[5], r->r[7]);
	} else if (which == KIT_IS_STRIKE && kit_strikes(k)) {
		const Blow b = kits[k].nboss ? boss_blow(k, r->r[7]) : (Blow){ kits[k].strike, k, 0, kits[k].moves[CROSSMOD_MOVE_STRIKE].anim, kits[k].moves[CROSSMOD_MOVE_STRIKE_HELD].anim, k == FOE, 0, 0, 0 };
		blows_step(&b, r->r[5], r->r[7]);
	} else call(BN6_EXIT_ATTACK, 0);
	return HOOK_CONTINUE;
}

bool kit_calls_next(HookRegs *r, uint32_t back) {
	const int s = hook_slot();
	r->r[5] = queue[s].r5;
	r->r[7] = queue[s].r7;
	if (queue[s].at >= queue[s].n) return false;
	const KitCall *c = &queue[s].call[queue[s].at++];
	memcpy(r->r, c->r, sizeof c->r);
	r->r[6] = c->r6;
	r->r[7] = c->r7;
	r->lr = back | 1;
	r->r[12] = c->fn | 1;
	return true;
}

/* (... and its second, come back to after each) */
static HookAct next_call(HookRegs *r, void *user) {
	(void)user;
	return kit_calls_next(r, code_at + NEXT) ? HOOK_JUMP : HOOK_CONTINUE;
}

/* what an attack of ours starts from */
static void set_up(uint32_t r7, uint8_t which) {
	hook_write16(r7 + 2, (uint16_t)(which << 8));
	hook_write32(r7 + 4, 0);
	hook_write32(r7 + 8, 0);
	hook_write32(r7 + 0xC, 0);
}

uint8_t kit_strike_set(uint32_t r7, int i, int power) {
	set_up(r7, KIT_IS_STRIKE);
	hook_write8(r7 + BOSS_MOVE, (uint8_t)i);
	hook_write16(r7 + 8, (uint16_t)power);
	hook_write16(r7 + 0x10, 0);
	return KIT_FAMILY;
}

void kit_combo_set(HookRegs *r) {
	if (!placed || !kit_combo(rules_of(r->r[5])) || hook_read8(r->r[7] + 3) != BN6_SWORD_TWICE) return;
	set_up(r->r[7], KIT_IS_COMBO);
	r->r[0] = KIT_FAMILY;
}

static Asked *asked_of(uint32_t he) { return &asked[hook_slot()].of[kit_is_beside(he) ? BESIDE : hook_read8(he + BN6_T1_ALLIANCE) & 1u]; }

/* his special in r7: its family */
static uint8_t special_set(int k, uint32_t he, uint32_t r7) {
	const CrossmodSpecial is = kits[k].special;
	const CrossmodStrike *own = is == CROSSMOD_OWN_SPECIAL ? strike_at(k, CROSSMOD_ON_LEFT) : NULL;
	int base, rate;
	if (own) {
		asked_of(he)->waits = own->wait;
		return kit_strike_set(r7, CROSSMOD_ON_LEFT, 0);
	}
	crossmod_special_power(is, CROSSMOD_SHOT, &base, &rate);
	set_up(r7, is == CROSSMOD_REFLECT ? BN6_REFLECT_KIND : 0);
	hook_write8(r7 + 5, is == CROSSMOD_REFLECT ? BN6_REFLECT_LOCK : BN6_ANTIDMG_LOCK);
	hook_write16(r7 + 8, (uint16_t)(base + rate * (int)kit_attack_of(he)));
	if (is == CROSSMOD_REFLECT) hook_write32(r7 + 0xC, BN6_REFLECT_LOOK);
	else hook_write16(r7 + 0x10, BN6_ANTIDMG_FOR);
	return is == CROSSMOD_REFLECT ? BN6_REFLECT_FAMILY : BN6_ANTIDMG_FAMILY;
}

/* (r6 his AI data, the power attack on B and Left about to be set up: where it is his own, his shield or his special) */
static HookAct left_power(HookRegs *r, void *user) {
	(void)user;
	const int k = rules_of(r->r[5]);
	if (!kit_left(k) || hook_read8(r->r[6] + BN6_AI_POWER_C) != kit_left(k)) return HOOK_CONTINUE;
	if (kit_shields(k)) {
		set_up(r->r[7], KIT_IS_SHIELD);
		hook_write8(r->r[7] + 5, GUARD_LOCK);
		r->r[0] = KIT_FAMILY;
	} else r->r[0] = special_set(k, r->r[5], r->r[7]);
	r->r[12] = BN6_LEFT_POWER_SET | 1;
	return HOOK_JUMP;
}

/* (BN6 has the one back come within 8 frames of B, and looks only where he could act as it does. His shield is asked for by the
 * two together, whichever was first, and comes up as soon as he can: `last` his keys before `keys`. His special is BN6's own lock's
 * to keep till it is his again, which counts no further than a byte) */
static void asks(Asked *a, uint32_t he, uint32_t keys) {
	const uint32_t ai = hook_read32(he + BN6_T1_AI_DATA), last = hook_read16(ai + BN6_AI_HELD);
	if (!hook_read32(BN6_BATTLE_TIMER)) a->waits = 0;
	if (a->waits && --a->waits) hook_write8(ai + BN6_AI_LEFT_HOLD, 2);
	const uint32_t both = BN6_KEY_B | (facing(he) > 0 ? BN6_KEY_LEFT : BN6_KEY_RIGHT);
	a->held = keys & BN6_KEY_B ? (uint8_t)(a->held < 0xFF ? a->held + 1 : 0xFF) : 0;
	if ((keys & both) == both && (last & both) != both && a->held <= ASKED_WITHIN) a->left = ASKED_FOR;
	else if (a->left) --a->left;
}

/* (r7 a side, r3 its keys, r4 his AI data with the last) */
static HookAct keys_new(HookRegs *r, void *user) {
	(void)user;
	const uint32_t he = hook_read32(BN6_BATTLE_PLAYERS + (r->r[7] & 1u) * BN6_BATTLE_PLAYER_STEP);
	if (he) asks(&asked[hook_slot()].of[r->r[7] & 1u], he, r->r[3]);
	return HOOK_CONTINUE;
}

void kit_beside_keys(uint32_t he, uint16_t keys) {
	asks(&asked[hook_slot()].of[BESIDE], he, keys);
}

/* (r5 he, r4 his AI data: as he stands, for asked for in a step it is lost at the step's end) */
static HookAct left_asked(HookRegs *r, void *user) {
	(void)user;
	Asked *a = asked_of(r->r[5]);
	const int k = rules_of(r->r[5]);
	if (!a->left || hook_read8(r->r[4] + BN6_AI_LEFT_HOLD) || hook_read8(r->r[5] + BN6_T1_ACTION) != BN6_MEGAMAN_READY) return HOOK_CONTINUE;
	if (!kit_left(k) || hook_read8(r->r[4] + BN6_AI_POWER_C) != kit_left(k)) return HOOK_CONTINUE;
	a->left = 0;
	hook_write32(r->r[4] + BN6_AI_FLAGS, (hook_read32(r->r[4] + BN6_AI_FLAGS) & ~GUN_ASKED) | BN6_LEFT_REQUEST);   /* (the gun is looked at before it) */
	hook_write8(r->r[4] + BN6_AI_LEFT_WINDOW, 0);
	r->r[12] = BN6_SHOT_ASKED | 1;
	return HOOK_JUMP;
}

static bool ours(uint8_t how) { return how == UNFLASHED || how == UNSEEN || how == KIT_ONE_PANEL; }

/* (r5 a sword's hit, r3 what it leaves: a slash before the last no flash, which the next would pass through; none of them seen, nor flying on) */
static HookAct sword_leaves(HookRegs *r, void *user) {
	(void)user;
	const uint8_t how = hook_read8(r->r[5] + BN6_T1_PARAM + 1);
	if (!ours(how)) return HOOK_CONTINUE;
	hook_write8(r->r[5], hook_read8(r->r[5]) & (uint8_t)~BN6_OBJECT_SHOWN);
	hook_write16(r->r[5] + BN6_T1_TIMER, 0);
	if (how != UNFLASHED) return HOOK_CONTINUE;
	r->r[3] = BN6_LEAVES_FLINCH;
	r->r[12] = BN6_SWORD_LEAVES_NEXT | 1;
	return HOOK_JUMP;
}

/* (... over what it reaches) */
static HookAct sword_reaches(HookRegs *r, void *user) {
	(void)user;
	const uint8_t how = hook_read8(r->r[5] + BN6_T1_PARAM + 1);
	if (!ours(how) || how == KIT_ONE_PANEL) return HOOK_CONTINUE;
	r->r[0] = how == UNSEEN ? BN6_REGION_LIFESWORD : BN6_REGION_WIDE_LONG;
	r->r[12] = BN6_SWORD_REACHES_NEXT | 1;
	return HOOK_JUMP;
}

/* (... and it stays there, where BN6's flies on down the row) */
static HookAct sword_moves(HookRegs *r, void *user) {
	(void)user;
	if (!ours(hook_read8(r->r[5] + BN6_T1_PARAM + 1))) return HOOK_CONTINUE;
	const uint16_t t = hook_read16(r->r[5] + BN6_T1_TIMER);
	hook_write16(r->r[5] + BN6_T1_TIMER, (uint16_t)(t + 1));
	r->r[12] = (t < LASTS ? BN6_SWORD_MOVED : BN6_SWORD_ENDS) | 1;
	return HOOK_JUMP;
}

/* (... and it stays unseen where BN6 has one that struck blink) */
static HookAct sword_blinks(HookRegs *r, void *user) {
	(void)user;
	const uint8_t how = hook_read8(r->r[5] + BN6_T1_PARAM + 1);
	if (!ours(how)) return HOOK_CONTINUE;
	r->r[12] = BN6_SWORD_BLINKED | 1;
	return HOOK_JUMP;
}

/* ---- his gun ---- */

/* (`user` its move; the animation of a shot just set) */
static HookAct gun_held(HookRegs *r, void *user) {
	const CrossmodMove *m = move(looks_of(r->r[5]), (int)(uintptr_t)user);
	if (m) hook_write8(r->r[5] + BN6_T1_ANIM, (uint8_t)m->anim);
	return HOOK_CONTINUE;
}

/* (... and the flash at MegaMan's buster's mouth, which his pictures have at his gun's) */
static HookAct gun_flash(HookRegs *r, void *user) {
	const bool charged = user != NULL;
	if (!move(looks_of(r->r[5]), charged ? CROSSMOD_MOVE_GUN_CHARGED : CROSSMOD_MOVE_GUN)) return HOOK_CONTINUE;
	r->r[12] = (charged ? BN6_SHOT_FLASHED_CHARGED : BN6_SHOT_FLASHED) | 1;
	return HOOK_JUMP;
}

/* ---- his sparks ---- */

/* (r5 the glow round one who charges, r2 its sprite's number: a B charge's his own) */
static HookAct sparks(HookRegs *r, void *user) {
	(void)user;
	const uint32_t he = hook_read32(r->r[5] + BN6_ARM_EFFECT_OF), ai = hook_read32(he + BN6_T1_AI_DATA);
	if (r->r[2] != BN6_GLOW_SPRITE && r->r[2] != BN6_GLOW_SPRITE_CHIP) return HOOK_CONTINUE;
	if (hook_read8(ai) != 2 || hook_read8(ai + 1)) return HOOK_CONTINUE;
	const int k = looks_of(he);
	if (k >= 0 && in[k] && kits[k].sparks) r->r[2] = KIT_SPARKS + (uint32_t)k;
	return HOOK_CONTINUE;
}

/* (r4 he who charges, r5 his glow: one who fights by himself shows none and is not heard, whichever side he is on) */
static HookAct unseen_glow(HookRegs *r, void *user) {
	(void)user;
	if (rules_of(r->r[4]) != FOE && !kit_is_beside(r->r[4])) return HOOK_CONTINUE;
	hook_write8(r->r[5], hook_read8(r->r[5]) & (uint8_t)~BN6_OBJECT_SHOWN);
	r->r[12] = BN6_GLOW_DONE | 1;
	return HOOK_JUMP;
}

/* ---- his shield in the air ---- */

static bool is_thrown(uint32_t o) { return hook_read8(o + BN6_T1_TYPE) == BN6_T3_WAVE && hook_read8(o + BN6_T1_PARAM + 2) == MARK; }

uint32_t kit_sprite_of(const HookRegs *r) {
	const uint32_t k = r->r[3] / 4 - KIT_SPARKS;
	if (r->r[2] == 4 * BN6_SPRITES_GLOW) return k < WHO && in[k] ? kits[k].sparks : 0;
	if (r->r[2] != 4 * BN6_SPRITES_ATTACKS || r->r[3] != 4 * BN6_WAVE_SPRITE) return 0;
	const uint32_t o = hook_read32(r->sp + 4), by = hook_read8(o + BN6_T1_PARAM + 1), whose = by & 0xF;   /* (as wave_sprite_of) */
	if (blows_sent(o)) return whose >= WHO || !in[whose] ? 0 : sent_at((int)whose, by >> 4 & (CROSSMOD_BOSS - 1));
	return is_thrown(o) && whose < WHO && in[whose] ? kits[whose].thrown : 0;
}

/* the way it flies */
static int flies(uint32_t o) { return hook_read8(o + BN6_T1_PARAM + 3) & BACK ? -facing(o) : facing(o); }
static bool last_column(uint32_t o) { return !(hook_read8(o + BN6_T1_PARAM + 3) & BACK) && hook_read8(o + BN6_T1_PANEL_X) == (facing(o) > 0 ? BN6_FIELD_COLUMNS_LAST : 1); }
static void moves_by(uint32_t o, int sixteenths) { hook_write32(o + BN6_WAVE_X, hook_read32(o + BN6_WAVE_X) + (uint32_t)sixteenths); }

/* (r5 a wave, r0 its panel's flags: his flies over a hole) */
static HookAct flies_over(HookRegs *r, void *user) {
	(void)user;
	if (is_thrown(r->r[5]) || blows_sent(r->r[5])) r->r[0] |= r->r[3];
	return HOOK_CONTINUE;
}

/* the charged attack that sent wave `o`, NULL none of these */
static const CrossmodStrike *sent_by(uint32_t o) {
	const uint32_t by = blows_sent(o) ? hook_read8(o + BN6_T1_PARAM + 1) : WHO, whose = by & 0xF;
	return whose >= WHO || !in[whose] ? NULL : strike_at((int)whose, by >> 4 & (CROSSMOD_BOSS - 1));
}

/* (r5 a wave come up on a panel, about to rumble: his comes in from the panel's edge, in silence) */
static HookAct comes_in(HookRegs *r, void *user) {
	(void)user;
	const CrossmodStrike *strike = sent_by(r->r[5]);
	if (!is_thrown(r->r[5]) && !strike) return HOOK_CONTINUE;
	if (strike) blows_in(r->r[5], strike);
	else moves_by(r->r[5], -flies(r->r[5]) * PANEL_W / 2 * 65536);
	r->r[12] = BN6_WAVE_RUMBLED | 1;
	return HOOK_JUMP;
}

/* (each frame of one: his slides on, and to and fro on the last column) */
static HookAct slides(HookRegs *r, void *user) {
	(void)user;
	const uint32_t o = r->r[5];
	const CrossmodStrike *strike = sent_by(o);
	if (strike) blows_on(o, strike);
	if (!is_thrown(o)) return HOOK_CONTINUE;
	const bool turns = last_column(o) && hook_read16(o + BN6_WAVE_LEFT) <= BN6_WAVE_FAST / 2;
	moves_by(o, (turns ? -1 : 1) * flies(o) * PANEL_W * 65536 / BN6_WAVE_FAST);
	return HOOK_CONTINUE;
}

/* (r5 a wave about to send the next, r0 its column: his back from the last one, and gone where he threw it from) */
static HookAct flies_on(HookRegs *r, void *user) {
	(void)user;
	const uint32_t o = r->r[5];
	const CrossmodStrike *strike = sent_by(o);
	if (strike && blows_next(o, strike, r)) {
		r->r[12] = BN6_WAVE_SENT | 1;
		return HOOK_JUMP;
	}
	if (!is_thrown(o)) return HOOK_CONTINUE;
	const uint8_t trip = hook_read8(o + BN6_T1_PARAM + 3);
	const bool turns = last_column(o);
	const int at = hook_read8(o + BN6_T1_PANEL_X);
	hook_write16(o + BN6_WAVE_LINGERS, 1);
	if (turns) hook_write8(o + BN6_T1_PARAM + 3, trip | BACK);
	const int to = at + flies(o);
	r->r[0] = (uint32_t)to;
	if (!(trip & BACK) && !turns) return HOOK_CONTINUE;
	if (to != (trip & 0x7F)) return HOOK_CONTINUE;
	r->r[12] = BN6_WAVE_SENT | 1;
	return HOOK_JUMP;
}

/* ---- his charged attack's charge ---- */

/* (each mod's its own, the power attack's row in BN6's table every one's) */
static HookAct charge_read(HookRegs *r, void *user) {
	(void)user;
	const uint32_t of = r->r[1] / BN6_CHARGE_ROW;
	const int k = of == BN6_POWER_UNUSED5 || of == BN6_POWER_UNUSED6 ? rules_of(r->r[5]) : -1;
	const bool chip = of == BN6_POWER_UNUSED6;
	if (chip ? !kit_of(k) : !kit_strikes(k)) return HOOK_CONTINUE;
	const CrossmodStrike *s = strike_at(k, 0);
	const int held = chip ? kits[k].holds.time : s->charge - s->less * (int)(r->r[1] % BN6_CHARGE_ROW / 2);
	r->r[0] = (uint32_t)(held < 1 ? 1 : held);
	r->r[12] = BN6_CHARGE_WAS_READ | 1;
	return HOOK_JUMP;
}

/* ---- put in ---- */

bool kit_install(uint32_t at, int (*rules)(uint32_t object), int (*looks)(uint32_t object)) {
	static const struct { uint32_t at; uint16_t code; } words[] = BN6_KIT_CODE;
	static const struct { uint32_t at; HookAct (*fn)(HookRegs *r, void *user); void *user; } hooks[] = {
		{ BN6_LEFT_POWER, left_power, NULL },
		{ BN6_CHARGE_READ, charge_read, NULL },
		{ BN6_SWORD_LEAVES, sword_leaves, NULL },
		{ BN6_SWORD_BLINKS, sword_blinks, NULL },
		{ BN6_SWORD_REACHES, sword_reaches, NULL },
		{ BN6_SWORD_MOVES, sword_moves, NULL },
		{ BN6_LEFT_ASKED, left_asked, NULL },
		{ BN6_KEYS_NEW, keys_new, NULL },
		{ BN6_SHOT_HELD, gun_held, (void *)CROSSMOD_MOVE_GUN },
		{ BN6_SHOT_HELD_CHARGED, gun_held, (void *)CROSSMOD_MOVE_GUN_CHARGED },
		{ BN6_SHOT_FLASHES, gun_flash, NULL },
		{ BN6_SHOT_FLASHES_CHARGED, gun_flash, (void *)1 },
		{ BN6_GLOW_PICKED, sparks, NULL },
		{ BN6_GLOW_STAGE, unseen_glow, NULL },
		{ BN6_WAVE_STANDS, flies_over, NULL },
		{ BN6_WAVE_STOOD, flies_over, NULL },
		{ BN6_WAVE_RUMBLES, comes_in, NULL },
		{ BN6_WAVE_COUNTS, slides, NULL },
		{ BN6_WAVE_SENDS, flies_on, NULL },
	};
	static const uint16_t code[] = {
		0xB5D0,           /* push {r4,r6,r7,lr} */
		0x46C0, 0x46C0,   /* nop; nop: begun, next_call */
		0xBDD0,           /* pop {r4,r6,r7,pc} */
		0, 0, 0, 0,
		0xB500, 0x2000 | KIT_IS_STRIKE, 0x0200, 0x8078,   /* KIT_POWER: push {lr}; movs r0,#which; lsls r0,#8; strh r0,[r7,#2] */
		0x2000, 0x6078, 0x60B8, 0x60F8, 0x6138,           /* movs r0,#0; str r0,[r7,#4] and +8, +0xc, +0x10: its frames, left as they were by a change of form */
		0x2000 | KIT_FAMILY, 0xBD00,                      /* movs r0,#its family; pop {pc} */
	};
	uint8_t out[KIT_SIZE] = { 0 };
	for (size_t i = 0; i < sizeof words / sizeof *words; ++i)
		if (rom_u16(words[i].at - BUS) != words[i].code) {
			fprintf(stderr, "crossmod: BN6's code at %08X is not as expected: no moves of his own\n", (unsigned)words[i].at);
			return false;
		}
	rules_of = rules;
	looks_of = looks;
	code_at = at;
	for (size_t i = 0; i < sizeof code / sizeof *code; ++i) put16(out + 2 * i, code[i]);
	emu_write(at, out, sizeof out);
	placed = xattack_grow() && xattack_set(KIT_FAMILY, at | 1) && emu_hook(at + KIT_BEGIN, begun, NULL) && emu_hook(at + NEXT, next_call, NULL) &&
		hook_keep_slots(asked, sizeof *asked);
	for (size_t i = 0; placed && i < sizeof hooks / sizeof *hooks; ++i) placed = emu_hook(hooks[i].at, hooks[i].fn, hooks[i].user);
	placed = placed && hold_install(at + KIT_HOLD);
	if (!placed) fprintf(stderr, "crossmod: a hook of his own moves found no place\n");
	return placed;
}

uint32_t kit_put(int k, const CrossmodPut *put, uint32_t at, uint32_t most) {
	const CrossmodSprite *of[3] = { put->thrown, put->sparks, put->flown };
	CrossmodKit kit = { .slash = put->sprite->slash, .strike = crossmod_strike(put->charged), .nboss = put->nmoves, .holds = put->holds, .special = put->special };
	uint32_t *to[3] = { &kit.thrown, &kit.sparks, &kit.flown };
	const uint32_t end = at + most;
	memcpy(kit.moves, put->sprite->moves, sizeof kit.moves);
	bool any = of[0] || of[1] || put->holds.row || put->special != CROSSMOD_NO_SPECIAL;
	for (int i = 0; i < CROSSMOD_MOVES; ++i) any |= kit.moves[i].anim > 0;
	if (!any) { kit_known(k, NULL); return at; }
	for (int i = 0; put->moves && i < (kit.nboss ? kit.nboss : CROSSMOD_ONS); ++i) {
		kit.boss[i] = crossmod_strike((CrossmodCharged)put->moves[i]);
		for (int j = 0; j < i; ++j) if (put->boss[i] && put->boss[j] == put->boss[i]) kit.sent[i] = kit.sent[j];
		if (kit.boss[i] && kit.boss[i]->other && kit.boss[i]->act == STRIKE_FLIES && !kit.boss[i]->flies && end - at >= BLOWS_ICE) {
			uint8_t ice[BLOWS_ICE];
			const uint32_t size = blows_ice(ice);
			if (size) emu_write(kit.sent[i] = at, ice, size), at = (at + size + 15u) & ~15u;
		}
		if (kit.sent[i] || !put->boss[i] || put->boss[i]->size > end - at) continue;
		emu_write(kit.sent[i] = at, put->boss[i]->data, put->boss[i]->size);
		at = (at + (uint32_t)put->boss[i]->size + 15u) & ~15u;
	}
	for (int i = 0; i < 3; ++i) {
		if (!of[i] || of[i]->size > end - at) continue;
		emu_write(at, of[i]->data, of[i]->size);
		*to[i] = at;
		at = (at + (uint32_t)of[i]->size + 15u) & ~15u;
	}
	kit_known(k, &kit);
	return at;
}
