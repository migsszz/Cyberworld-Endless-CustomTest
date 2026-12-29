/* Options' Accessibility in a run (assist.h, docs/game/accessibility.md):
 * the choices that change how it plays, given each frame to the parts that
 * hold BN6's hooks, MegaMan's HP after a battle, and a deletion that leads
 * back to the last save. Declared in director_state.h. */
#include "director_state.h"

#include "assist.h"
#include "battle_hurt.h"
#include "bn6.h"
#include "cinema.h"
#include "director.h"
#include "emu.h"
#include "encounter.h"
#include "game.h"
#include "run.h"
#include "save.h"
#include "shake_off.h"

_Static_assert((int)ENCOUNTERS_HALF == (int)ASSIST_RANDOM_HALF && (int)ENCOUNTERS_NONE == (int)ASSIST_RANDOM_NONE, "the choices are the encounters'");

static bool back;   /* the run goes on from its last save after a deletion: full HP once he stands there */

static void full_hp(void) {
	uint16_t max = emu_read16(BN6_NAVI_MAX_HP);
	uint8_t b[2] = { (uint8_t)max, (uint8_t)(max >> 8) };
	emu_write(BN6_NAVI_HP, b, sizeof b);
}

void assist_run_frame(void) {
	battle_hurt_scale(assist_percent(ASSIST_TAKEN), assist_percent(ASSIST_DEALT));
	emu_encounters_thin(assist_now(ASSIST_RANDOM));
	shake_off(assist_still());
	if (!D.active) return;
	if (assist_helps()) run.helpers |= HELP_ASSIST;
	if (back && on_map()) {
		back = false;
		full_hp();
	}
}

void assist_run_stop(void) {
	battle_hurt_scale(100, 100);
	emu_encounters_thin(ENCOUNTERS_ALL);
}

void assist_run_battle_over(void) {
	if (assist_now(ASSIST_HP) == ASSIST_HP_FULL) full_hp();
}

bool assist_run_goes_back(void) {
	if (assist_now(ASSIST_DEFEAT) != ASSIST_DEFEAT_SAVE || !load_run()) return false;
	battle_forget();
	director_stop();
	cinema_reset();
	back = true;
	emu_resume_requested = true;
	scene_set(&scene_emu);
	return true;
}
