/* lib_hub.h. */
#include "lib_hub.h"

#include <stdio.h>
#include <string.h>

#include "bn6.h"
#include "debug.h"
#include "director_folder.h"
#include "director_home.h"
#include "director_layer.h"
#include "director_state.h"
#include "economy.h"
#include "emu.h"
#include "flags.h"
#include "game.h"
#include "gamecall.h"
#include "guardians.h"
#include "lanhp.h"
#include "lib_mode.h"
#include "lib_pull.h"
#include "liberation_words.h"
#include "navicust.h"
#include "run.h"
#include "script_kit.h"
#include "scripts.h"
#include "shop.h"
#include "talk.h"
#include "text.h"

#define PULL_OPEN_FLAG 0x147D   /* (the lab's own, LAB_OPEN_FLAG: in this mode its station is the pull's) */
#define PAY_FRAGS 8             /* a mission's BugFrags: most of a pull */

static struct { int zenny, frags, hp; bool board; } paid;   /* the last mission's pay, for MegaMan's word on it */

/* ---- a mission won ---- */

/* What an act's guardian and its two layers pay a dive (docs/game/economy/):
 * his five HPMemory, the ExpMemry of his act, and zenny for some two pulls */
int lib_hub_mission_won(void) {
	int depth = run.depth, next = lib_mission_depth(lib_depth_mission(depth) + 1);
	paid.zenny = econ_payout(ECON_REQUEST, depth, 0) * 2;
	paid.frags = PAY_FRAGS;
	paid.hp = SCRIPTS_BOSS_HP_MEMORIES;
	paid.board = navicust_expmemry(depth + 1) && key_item(SCRIPTS_EXP_MEMORY) < 2;
	game_call(BN6_GIVE_ZENNY, (uint32_t)paid.zenny, 0);
	game_call(BN6_GIVE_BUGFRAGS, (uint32_t)paid.frags, 0);
	game_call(BN6_GIVE_ITEM | 1u, SCRIPTS_HP_MEMORY, (uint32_t)paid.hp);
	if (paid.board) game_call(BN6_GIVE_ITEM | 1u, SCRIPTS_EXP_MEMORY, 1);
	/* (past the first six, Beast Out, as a dive past the Cybeast has it) */
	if (next > CYCLE_LAYERS && !run_formless()) flag_set(BN6_FLAG_BEAST_OUT);
	if (run.lib_wins < 255) ++run.lib_wins;
	lib_board_note();
	if (emu_debug_on()) fprintf(stderr, "liberation mode: mission %d won, %d zenny, the next at layer %d\n", run.lib_wins, paid.zenny, next);
	return next;
}

bool lib_hub_board(void) {
	if (run.lib_board == run.lib_allies && !memcmp(run.lib_made, run.lib_team, sizeof run.lib_made)) return true;
	lib_board_note();
	note_folder_codes();
	return new_layer();
}

/* ---- the shops ---- */

static ShopItem chips[SHOP_MAX_ITEMS], programs[SHOP_MAX_ITEMS];
static int nchips, nprograms;
static enum { STOCK_SET, STOCK_NEW, STOCK_KEPT } stock_due;   /* the visit's, for its first frame on the map */

void lib_hub_shops(void) { stock_due = STOCK_KEPT; }

/* The visit's stock, from the run's seed and the mission ahead, as MegaMan
 * stands on the map: a run that starts here has BN6's own lists set up
 * after the visit is */
static void stock(bool fresh) {
	uint32_t was = rng_state();
	rng_seed(run.seed ^ 0x53484F50u ^ (uint32_t)run.depth * 2654435761u);   /* "SHOP" */
	nchips = shop_dealer_stock(run.depth, -1, -1, chips);
	nprograms = shop_program_stock(run.depth, programs);
	rng_restore(was);
	shop_install(SHOP_DEALER, chips, nchips, !fresh);
	shop_install(SHOP_PROGRAMS, programs, nprograms, !fresh);
	if (emu_debug_on()) fprintf(stderr, "liberation mode: %d chips and %d programs on sale\n", nchips, nprograms);
}

/* ---- the keepers ---- */

static void say(int keeper, TextArchive *t) {
	static uint8_t out[TEXT_ARCHIVE_MAX];
	if (!lanhp_base_say(keeper, out, ta_build(t, out)) && emu_debug_on()) fprintf(stderr, "liberation mode: keeper %d's words did not fit\n", keeper);
}

static void pull_words(void) {
	static TextArchive t;
	bool first = true;
	ta_begin(&t);
	ta_script(&t);
	ta_pages(&t, run.lib_pulls ? "Ready for another pull?" :
		"Hi,MegaMan! I'm on your Liberation Team.|This capsule picks up Navis lost in the Dark.|Chips and programs,too!|Your first three pulls are on me.",
		FACE_LAB, &first);
	ta_flag_set(&t, PULL_OPEN_FLAG);
	ta_end(&t);
	say(LANHP_PULL, &t);
}

void lib_hub_visit(bool fresh) {
	static TextArchive t;
	flag_clear(PULL_OPEN_FLAG);
	flag_set(LANHP_LAB_GONE_FLAG);
	flag_set(LANHP_SPAR_GONE_FLAG);
	stock_due = fresh ? STOCK_NEW : STOCK_KEPT;
	pull_words();
	ta_begin(&t);
	ta_shop(&t, SHOP_DEALER, FACE_NAVI, "Chips for your next mission!", NULL, "Sold out! Come back after the mission.", -1);
	say(LANHP_CHIPS, &t);
	ta_begin(&t);
	ta_shop(&t, SHOP_PROGRAMS, FACE_TECH, "NaviCust programs,for BugFrags!", NULL, "Sold out!|I'll have more after your mission.", -1);
	say(LANHP_PROGRAMS, &t);
}

void lib_hub_frame(void) {
	static int pulls = -1;
	if (!home_in_hp() || emu_read8(BN6_CHATBOX) || talk_busy() || !on_map()) return;
	if (stock_due) {
		stock(stock_due == STOCK_NEW);
		stock_due = STOCK_SET;
	}
	if (pulls != run.lib_pulls) { pulls = run.lib_pulls; pull_words(); }
	if (!flag_get(PULL_OPEN_FLAG)) return;
	flag_clear(PULL_OPEN_FLAG);
	lib_pull_open();
}

/* ---- MegaMan's words ---- */

const char *lib_hub_arrival_words(void) {
	static char w[512];
	if (!run.lib_wins)
		return "@M Lan,this is our Liberation base!|@M Upstairs there's the Navi Pull,and the shops are next door.|"
			"@M Requests are on the board by the stairs.|@M Set the team in the PET. The pink pad starts the mission!";
	if (!paid.zenny) return "@M Back at base,Lan! Who's coming on the next mission?";
	snprintf(w, sizeof w, "@M Mission %d,liberated!|@M We got %d Zenny,%d BugFrags and %d HPMemory!%s", run.lib_wins, paid.zenny, paid.frags, paid.hp,
		paid.board ? "|@M And an ExpMemry for the NaviCust!" : "");
	return w;
}

const char *lib_hub_pad_words(void) {
	static char w[256];
	uint8_t team[LIB_TEAM_MATES];
	int mission = lib_depth_mission(run.depth), n = lib_team_set(team);
	const char *foe = guardian(run_darkloid((run.depth - 1) % CYCLE_LAYERS / 3, biome_for_depth(run.depth)))->name;
	snprintf(w, sizeof w, "@M Mission %d is through here! %s's waiting.%s", mission, foe,
		n ? "" : lib_recruits() ? "|@M Nobody's on the team yet. Set it in the PET!" : "|@M Let's try the Navi Pull upstairs first!");
	return w;
}
