/* battle_hurt.h. The one hook on object_subtractHP (docs/rom/battle.md): r5
 * the object, r0 the damage, 0 for most objects on most frames. It runs on
 * the core's thread and reads what was set between frames. */
#include "battle_hurt.h"

#include "battle_spare.h"
#include "bn6.h"
#include "bn6_forms.h"
#include "bn6_panels.h"
#include "buddy_field.h"
#include "emu.h"
#include "events.h"
#include "hook.h"
#include "lib_body.h"
#include "navi_traits.h"

static volatile int percent[2] = { 100, 100 };   /* by the object's side: MegaMan's (BN6_T1_ALLIANCE 0), the enemies' */
static uint32_t left[2];                         /* ... the hundredths of a point their last blow left (the hook's) */
static void (*volatile guard)(Blow *b);
static volatile bool watched;
static bool hooked;

/* MegaMan's object: the first of the battle's objects in play on his side */
static uint32_t megaman_object(void) {
	for (uint32_t k = 0; k < BN6_T1_COUNT; ++k) {
		uint32_t o = BN6_T1_OBJECTS + k * BN6_T1_SIZE;
		if ((hook_read8(o + BN6_T1_IN_PLAY) & 1) && hook_read8(o + BN6_T1_ALLIANCE) == 0) return o;
	}
	return 0;
}

/* The Navis' and viruses' objects alone: a rock's HP and an attack's are BN6's */
static void scale(Blow *b) {
	if (b->object - BN6_T1_OBJECTS >= BN6_T1_COUNT * BN6_T1_SIZE) return;
	int side = hook_read8(b->object + BN6_T1_ALLIANCE) != 0;
	if (percent[side] == 100) return;
	uint32_t hundredths = b->taken * (uint32_t)percent[side] + left[side];
	b->taken = hundredths / 100;
	left[side] = hundredths % 100;
}

/* Every HP loss can trigger a rescue. Only the player's hit damage call
 * counts for ProtoMan. NaviCust drain and poison use other calls to the
 * same routine, even when they take HP on the same frame as a hit. */
static void watch(HookRegs *r, Blow *b) {
	if (b->object != megaman_object()) return;
	b->taken = battle_spare_blow(b->taken, b->hp);
	if ((r->lr & ~1u) == BN6_PLAYER_HIT_RETURN) hook_post(r, EV_MEGAMAN_HIT);
}

static HookAct hurt(HookRegs *r, void *user) {
	(void)user;
	if (!r->r[0]) return HOOK_CONTINUE;
	Blow b = { .object = r->r[5], .hp = hook_read16(r->r[5] + BN6_T1_HP), .dealt = r->r[0], .taken = r->r[0] };
	if (!b.hp) return HOOK_CONTINUE;
	scale(&b);
	if (navi_traits() && !lib_body_worn() && b.object == megaman_object()) b.taken = navi_traits_hurt(b.object, b.taken, b.hp, (r->lr & ~1u) == BN6_PLAYER_HIT_RETURN);
	if (navi_traits_ally() && b.object == megaman_object()) b.taken = navi_traits_ally_hurt(b.object, b.taken, (r->lr & ~1u) == BN6_PLAYER_HIT_RETURN);
	if (navi_traits_foe() && (b.object == hook_read32(BN6_BATTLE_PLAYERS + BN6_BATTLE_PLAYER_STEP) || buddy_field_own(b.object))) b.taken = navi_traits_foe_hurt(b.object, b.taken, (r->lr & ~1u) == BN6_PLAYER_HIT_RETURN);
	if (guard) guard(&b);
	if (watched) watch(r, &b);
	r->r[0] = b.taken;
	return HOOK_CONTINUE;
}

/* the hook on where a part wants it, off where none does */
static void settle(void) {
	bool wanted = percent[0] != 100 || percent[1] != 100 || guard || watched || navi_traits() || navi_traits_ally() || navi_traits_foe();
	if (wanted == hooked) return;
	if (wanted) hooked = emu_hook(BN6_SUBTRACT_HP, hurt, NULL);
	else {
		emu_unhook(BN6_SUBTRACT_HP);
		hooked = false;
	}
}

void battle_hurt_install(void) { battle_spare_install(); }

void battle_hurt_settle(void) { settle(); }

void battle_hurt_scale(int taken, int dealt) {
	if (percent[0] == taken && percent[1] == dealt) return;
	percent[0] = taken;
	percent[1] = dealt;
	settle();
}

void battle_hurt_guard(void (*fn)(Blow *b)) {
	guard = fn;
	settle();
}

void battle_hurt_watch(bool spare) {
	battle_spare_arm(spare);
	watched = true;
	settle();
}

bool battle_hurt_unwatch(void) {
	watched = false;
	settle();
	bool spared = battle_spare_down();
	battle_spare_arm(false);
	return spared;
}
