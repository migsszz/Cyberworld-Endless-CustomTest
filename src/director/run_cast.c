/* run_cast.h */
#include "run_cast.h"

#include "custom_hero.h"
#include "custom_mate.h"
#include "dive_link.h"
#include "lib_mode.h"
#include "own_foe.h"
#include "run.h"
#include "weekly.h"

static bool gone(uint32_t id) {
	static char path[1400];
	return id && !custom_hero_path(id, path, sizeof path);
}

void run_cast_note(bool again) {
	/* (the week's dive and a shared one are the same for everybody) */
	const bool shared = weekly_on() || dive_link_diving();
	own_foe_none(shared);
	if (again || run_liberation() || shared) return;
	const int n = custom_hero_count();
	for (int k = 0; k < LIB_CUSTOMS; ++k)
		if (gone(run.lib_custom[k])) run.lib_custom[k] = run.lib_command[k] = 0;
	/* (more than there is room for: from a place of the run's own on) */
	for (int i = 0; i < n && lib_custom_room(); ++i) {
		const uint32_t id = custom_hero_id((int)((run.seed + (uint32_t)i) % (uint32_t)n));
		if (!id || id == run.character || lib_custom_navi(id)) continue;
		for (int k = 0; k < LIB_CUSTOMS; ++k)
			if (!run.lib_custom[k]) { run.lib_custom[k] = id; break; }
	}
}

void run_cast_command(int navi) {
	const int k = lib_custom_slot(navi);
	if (k >= 0 && !run.lib_command[k]) run.lib_command[k] = (uint8_t)custom_mate_command(run.lib_custom[k]);
}
