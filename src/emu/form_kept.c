/* form_kept.h. */
#include "form_kept.h"

#include <stdio.h>

#include "bn6.h"
#include "bn6_forms.h"
#include "emu.h"
#include "hook.h"

enum { PHASE_BACK = 0, PHASE_SUMMON = 4, PHASE_FORM = 8, PHASE_END = 0xC };   /* the crossing's phases, [r7] */
enum { STEP_DARK = 0, STEP_CROSS = 4, STEP_LIGHT = 8 };                       /* the controller's steps, [r5 + 1] */
#define STATE_DONE 1       /* the crossing's state: its phase's first frame's work done, */
#define STATE_LEFT 0x10    /* ... its frames left */
#define MODE_CROSSING 4u   /* the controller's modes, its first byte */
#define MODE_OVER 8u

static volatile bool kept_on, quiet_on;

static bool megaman(uint32_t obj) { return obj == hook_read32(BN6_BATTLE_PLAYERS); }

/* (r5 the object hit, by what he is weak to) his Cross stays */
static HookAct unbroken(HookRegs *r, void *user) {
	(void)user;
	if (!kept_on || !megaman(r->r[5])) return HOOK_CONTINUE;
	r->r[12] = BN6_FORM_BREAK_NOT | 1;
	return HOOK_JUMP;
}

/* (the controller's step, r5 it) the battle neither darkened nor lit again */
static HookAct steps(HookRegs *r, void *user) {
	(void)user;
	if (!quiet_on) return HOOK_CONTINUE;
	int step = hook_read8(r->r[5] + 1);
	if (step == STEP_DARK) hook_write32(r->r[5], MODE_CROSSING | (uint32_t)STEP_CROSS << 8);
	if (step != STEP_LIGHT) return HOOK_CONTINUE;
	hook_write32(r->r[5], MODE_OVER);
	r->r[12] = BN6_CROSSING_STEPS_END | 1;
	return HOOK_JUMP;
}

/* (a frame of the crossing, r5 he, r7 its state) the summon passed over and no phase waited in */
static HookAct crossing(HookRegs *r, void *user) {
	(void)user;
	if (!quiet_on || !megaman(r->r[5])) return HOOK_CONTINUE;
	if (hook_read8(r->r[7]) == PHASE_SUMMON) hook_write16(r->r[7], PHASE_FORM);
	else if (hook_read8(r->r[7]) >= PHASE_FORM && hook_read8(r->r[7] + STATE_DONE)) hook_write16(r->r[7] + STATE_LEFT, 0);
	return HOOK_CONTINUE;
}

/* (his form's work done) its two sounds passed over */
static HookAct silent(HookRegs *r, void *user) {
	(void)user;
	if (!quiet_on || !megaman(r->r[5])) return HOOK_CONTINUE;
	r->lr = BN6_CROSSING_QUIET | 1;
	r->r[12] = BN6_CROSSING_HEIGHT_TO | 1;
	return HOOK_JUMP;
}

/* (he has been drawn white) and is not */
static HookAct unlit(HookRegs *r, void *user) {
	(void)user;
	if (!quiet_on || !megaman(r->r[5])) return HOOK_CONTINUE;
	uint32_t shade = r->r[5] + (hook_read8(r->r[5] + 2) & 0xF0u) + 0x15;
	hook_write8(shade, hook_read8(shade) & 0x0F);
	return HOOK_CONTINUE;
}

static void install(void) {
	static const struct { uint32_t at; uint16_t op; EmuHook fn; } hooks[] = {
		{ BN6_FORM_BREAK_TEST, 0x4288, unbroken }, { BN6_CROSSING_STEPS, 0x7868, steps }, { BN6_CROSSING_OF, 0x7DA8, crossing },
		{ BN6_CROSSING_HEIGHT, 0xF008, silent }, { BN6_CROSSING_WHITE, 0x8A38, unlit },
	};
	static bool done;
	if (done) return;
	done = true;
	bool ok = true;
	for (size_t i = 0; i < sizeof hooks / sizeof *hooks; ++i) ok = ok && emu_read16(hooks[i].at) == hooks[i].op;
	for (size_t i = 0; ok && i < sizeof hooks / sizeof *hooks; ++i) ok = emu_hook(hooks[i].at, hooks[i].fn, NULL);
	if (!ok) fprintf(stderr, "form_kept: the crossing is not as expected: an ally's form comes and breaks as BN6's own\n");
}

void form_kept(bool kept, bool quiet) {
	if (kept || quiet) install();
	kept_on = kept;
	quiet_on = quiet;
}
