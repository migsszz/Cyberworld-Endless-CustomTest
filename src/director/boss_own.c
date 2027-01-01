/* boss_own.h */
#include "boss_own.h"

#include <stdio.h>

#include "custom_mate.h"
#include "debug.h"
#include "director_state.h"
#include "dive_link.h"
#include "guardians.h"
#include "lib_mode.h"
#include "own_foe.h"
#include "run.h"
#include "story.h"
#include "weekly.h"

#define ONE_IN   4
#define MATE_SPARE 4   /* (custom_mate_body's place past the team's four) */

static bool plain(int navi) {
	return run.side_kind == LAYER_NORMAL && !layer.dark && run.biome != BIOME_NEST && !run_liberation() && !super_boss(navi) && !guardian_legend(navi) &&
		!guardian_battle_body(navi) && !weekly_on() && !dive_link_diving() && D.echo.rescue.stage != RESCUE_TAKEN && run.depth != story_stands_on();
}

const GuardianOwn *boss_own(int navi) {
	static GuardianOwn o;
	static char intro[320], defeat[160];
	const uint32_t id = plain(navi) ? own_foe_once_in(run.depth, 0x424F5353u, ONE_IN) : 0;   /* ("BOSS") */
	if (!id || !custom_mate_there(id)) return NULL;
	const int body = custom_mate_body(MATE_SPARE, id);
	if (body < 0) return NULL;
	/* (MegaMan never names who was to be here: he may not know; his data does) */
	snprintf(intro, sizeof intro, "@M Lan,that's no copy!|@L Huh!? Who is it,then?|The guardian? I beat you to it!|I'm %s! Let's see what you've got!|@L Battle routine,set!|@M Execute!!",
		custom_mate_name(id));
	snprintf(defeat, sizeof defeat, "Ugh... Not bad!|Here. It's %s's data.|You've earned it!", guardian(navi)->name);
	o = (GuardianOwn){ .id = id, .body = body, .intro = intro, .defeat = defeat };
	if (emu_debug_on()) fprintf(stderr, "guardian %d: %s stands in his arena\n", navi, custom_mate_name(id));
	return &o;
}
