/* The screen a player is on, in a word: a headless run's state says it, so
 * an agent reads where a batch of input left the game without a picture
 * (tools/cw.py, docs/devtools/agents-tools.md). */
#include "screen_name.h"

#include "arena_bn4.h"
#include "custom_below.h"
#include "devtools.h"
#include "director.h"
#include "display.h"
#include "folder_editor.h"
#include "game.h"
#include "jukebox.h"
#include "forms_screen.h"
#include "library.h"
#include "lib_team_screen.h"
#include "pet_navi.h"
#include "looks_screen.h"
#include "online_describe.h"
#include "options.h"
#include "platform.h"
#include "saves.h"
#include "saves_cloud.h"
#include "second.h"

void online_screen_describe(FILE *f) {
#ifndef __PSP__
	online_describe(f);
#endif
}

const char *screen_name(void) {
	if (devtools_open()) return "devmenu";
	const char *o = options_screen();
	if (o) return o;
	/* (SAVES and the ROMs screen are scenes of their own: their names) */
	if (scene_current() != &scene_emu) return scene_current() ? scene_current()->name : "none";
	if (director_keynote_on()) return "keynote";
	if (director_pick_shown()) return "reward-pick";
	if (director_fork_shown()) return "route";
	if (director_duel_shown()) return "duel";
	if (director_requests_shown()) return "requests";
	if (director_den_shown()) return "den";
	if (director_archive_shown()) return "archive";
	if (director_spar_shown()) return "spar";
	if (jukebox_shown()) return "jukebox";
	if (library_shown()) return "library";
	if (forms_screen_shown()) return "forms";
	if (looks_screen_shown()) return "looks";
	if (lib_team_screen_shown()) return "team";
	if (pet_navi_shown()) return "navi-page";
	if (director_pull_shown()) return "pull";
	return second_screen_word();
}

/* (Options and what shows over it, SAVES, the ROMs, a battle's chip
 * window: each its own lines where it is up, docs/devtools/scenarios.md,
 * The screens' lines) */
void screens_describe(FILE *f) {
	director_archive_describe(f);
	options_describe(f);
	saves_describe(f);
	saves_cloud_describe(f);
	launcher_describe(f);
	trade_preview_describe(f);
	if (scene_current() == &scene_emu) {
		custom_below_describe(f);
		folder_editor_describe(f);
		second_describe(f);
	}
	int still = platform_second_screen_still();
	if (still >= 0) {
		bool lcd3x;
		unsigned colours = platform_second_screen_look(&lcd3x);
		fprintf(f, "secondstill %d\nsecondlook %s%s%s\n", still, display_colour_word((LcdColour)(colours % LCD_COLOUR_COUNT)), lcd3x ? " lcd3x" : "",
			colours >= LCD_COLOUR_COUNT ? " filter" : "");
	}
#ifndef __PSP__
	if (dev.arena_bn4 && scene_current() == &scene_arena) arena_scene_describe(f);
#endif
}
