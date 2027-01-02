/* crossmod_hold.h */
#include "crossmod_hold.h"

#include "bn6.h"
#include "bn6_attacks.h"
#include "bn6_crossmod.h"
#include "bytes.h"
#include "crossmod_blows.h"
#include "crossmod_chips.h"
#include "crossmod_kit.h"
#include "emu.h"
#include "hook.h"

#define USED 0xAu   /* its first hook, past the chip's use, */
#define NEXT 0xCu   /* ... and its second */
#define SWORDS_FROM 0x4Cu   /* the four elements' swords, by their chip, as SlashCross charges them (0x08013276) */
#define SWORDS_TO   0x4Fu
#define MOST 9999

static uint32_t code_at;
/* (within a frame alone: the family the routine ends with, and the damage another chip's attack has, -1 none) */
static struct { uint32_t family; int power; } becomes[HOOK_CORES];

static const CrossmodHold *held_by(uint32_t he, int *k) {
	*k = kit_whose(he);
	const CrossmodKit *kit = kit_of(*k);
	return kit ? crossmod_hold(kit->holds.row) : NULL;
}

bool hold_charges(int k, uint32_t record, uint32_t id) {
	const CrossmodKit *kit = kit_of(k);
	if (!kit || !kit->holds.row || (hook_read8(record + 9) & 3) != 2) return false;
	return hook_read8(record + BN6_CHIP_ELEMENT) == kit->holds.element || (kit->holds.element == BN6_ELEMENT_SWORD && id >= SWORDS_FROM && id <= SWORDS_TO);
}

/* (r5 he, r7 his attack as the chip set it up, r0 its family) */
static HookAct used(HookRegs *r, void *user) {
	(void)user;
	int k, s = hook_slot();
	const CrossmodHold *h = held_by(r->r[5], &k);
	const uint32_t he = r->r[5], r7 = r->r[7];
	kit_calls(r);
	becomes[s].family = r->r[0];
	becomes[s].power = -1;
	if (!h) return HOOK_CONTINUE;
	const CrossmodStrike *strike = crossmod_strike(h->strike);
	if (h->chip) {
		kit_call(BN6_CHIP_ROUTE, h->chip);
		becomes[s].power = h->base + h->rate * (int)kit_attack_of(he);
	} else if (!h->uses) {
		const bool own = strike && (strike->base || strike->rate || strike->act == STRIKE_BLESSES);
		becomes[s].family = kit_strike_set(r7, CROSSMOD_ON_CHIP, own ? 0 : hook_read16(r7 + 8));
	} else {
		const int power = hook_read16(r7 + 8) * h->times / 10;
		hook_write16(r7 + 8, (uint16_t)(power > MOST ? MOST : power));
		const Blow b = { .s = strike, .k = k, .i = CROSSMOD_ON_CHIP, .pose = -1, .held = -1, .foe = hook_read8(he + BN6_T1_ALLIANCE) & 1 };
		if (strike) blows_beside(&b, he);
	}
	return HOOK_CONTINUE;
}

static HookAct next(HookRegs *r, void *user) {
	(void)user;
	const int s = hook_slot();
	const bool other = becomes[s].power >= 0;
	if (kit_calls_next(r, code_at + NEXT)) return HOOK_JUMP;
	if (other) hook_write16(r->r[7] + 8, (uint16_t)becomes[s].power);
	else r->r[0] = becomes[s].family;
	return HOOK_CONTINUE;
}

/* (r5 he, r7 his attack, a held chip's just set) */
static HookAct steps(HookRegs *r, void *user) {
	(void)user;
	int k;
	const CrossmodHold *h = held_by(r->r[5], &k);
	if (h && h->steps) hook_write8(r->r[7] + BN6_HELD_STEPS, 1);
	return HOOK_CONTINUE;
}

/* (r5 he: no lock is out to step to, so to the foe nearest him, and where none is to his own panel) */
static HookAct lock(HookRegs *r, void *user) {
	int k, x, y;
	const CrossmodHold *h = held_by(r->r[5], &k);
	if (!h || !h->steps || hook_read32(hook_read32(r->r[5] + BN6_T1_AI_DATA) + BN6_AI_LOCK)) return HOOK_CONTINUE;
	if (user) {
		x = hook_read8(r->r[5] + BN6_T1_PANEL_X), y = hook_read8(r->r[5] + BN6_T1_PANEL_Y);
		(void)blows_near(r->r[5], &x, &y);
		r->r[0] = (uint32_t)x, r->r[1] = (uint32_t)y;
	}
	r->r[12] = r->lr;
	return HOOK_JUMP;
}

bool hold_install(uint32_t at) {
	static const uint16_t code[] = {
		0xB500, 0x2000,           /* 00 push {lr}; movs r0,#0 */
		0x4B03, 0xF000, 0xF804,   /* 04 ldr r3,=BN6_CHIP_USE; bl 12 */
		0x46C0, 0x46C0,           /* 0A nop; nop: used, next */
		0xBD00, 0x46C0,           /* 0E pop {pc}; nop */
		0x4718,                   /* 12 bx r3 */
	};
	uint8_t out[HOLD_SIZE];
	_Static_assert(sizeof code + 4 == HOLD_SIZE, "a held chip's routine and its word");
	for (size_t i = 0; i < sizeof code / sizeof *code; ++i) put16(out + 2 * i, code[i]);
	put32(out + sizeof code, BN6_CHIP_USE | 1);
	emu_write(at, out, sizeof out);
	code_at = at;
	return emu_hook(at + USED, used, NULL) && emu_hook(at + NEXT, next, NULL) && emu_hook(BN6_HELD_SET, steps, NULL) &&
		emu_hook(BN6_LOCK_PANEL, lock, (void *)1) && emu_hook(BN6_LOCK_HELD, lock, NULL) && emu_hook(BN6_LOCK_LET_GO, lock, NULL);
}
