/* lib_pull.h. A pull is rolled from the run's seed and its count alone, so
 * the same one waits behind a CONTINUE; paid and given by BN6's own
 * routines on the frame its key is taken. */
#include "lib_pull.h"

#include <string.h>

#include "audio.h"
#include "bn6.h"
#include "bn6_trader.h"
#include "debug.h"
#include "director.h"
#include "director_board.h"
#include "director_folder.h"
#include "director_state.h"
#include "emu.h"
#include "game.h"
#include "gamecall.h"
#include "guardians.h"
#include "liberation_team.h"
#include "loot.h"
#include "navicust.h"
#include "powers.h"
#include "run.h"
#include "scripts.h"

LibPullView PV;

/* The allies still to find, those the player's ROMs have, into navi */
static int to_find(uint8_t navi[LIB_ALLIES], int *all) {
	int n = 0;
	*all = 0;
	for (int k = 0; k < LIB_ALLIES; ++k) {
		int a = lib_ally_navi(k);
		if (!lib_navi_there(a)) continue;
		++*all;
		if (!lib_recruited(a)) navi[n++] = (uint8_t)a;
	}
	return n;
}

static void counts(void) {
	uint8_t navi[LIB_ALLIES];
	PV.have[PULL_ZENNY] = (int)emu_read32(BN6_ZENNY);
	PV.have[PULL_BUGFRAGS] = (int)emu_read32(BN6_BUGFRAGS);
	for (int p = 0; p < PULL_PAYS; ++p) PV.cost[p] = lib_pull_cost(p, run.depth);
	PV.free = lib_pulls_free();
	PV.left = to_find(navi, &PV.allies);
}

void lib_pull_open(void) {
	uint32_t held = PV.was;
	memset(&PV, 0, sizeof PV);
	PV.shown = true;
	PV.was = held | KEY_A | KEY_B;
	counts();
	if (PV.have[PULL_ZENNY] < PV.cost[PULL_ZENNY] && PV.have[PULL_BUGFRAGS] >= PV.cost[PULL_BUGFRAGS]) PV.pay = PULL_BUGFRAGS;
	audio_sfx(SFX_DESC_OPEN);
}

static bool pay(void) {
	if (PV.free > 0) return true;
	if (PV.have[PV.pay] < PV.cost[PV.pay]) return false;
	uint32_t fn = PV.pay == PULL_ZENNY ? BN6_TAKE_ZENNY : BN6_TAKE_BUGFRAGS, took[2] = { 1, 0 };
	return game_call_ret(fn, (uint32_t)PV.cost[PV.pay], 0, 0, took) && !took[0];
}

/* The program a pull finds: one that fits beside those held, 0 none */
static int find_program(void) {
	uint8_t held[16];
	int n = board_programs(held, sizeof held), w, h;
	navicust_board(key_item(SCRIPTS_EXP_MEMORY), &w, &h);
	NaviProgram p = navicust_find(run.depth, held, n, w, h);
	for (int v = p.program * 4; p.program && p.program < NAVICUST_VARIANTS / 4 && v < p.program * 4 + 4; ++v) {
		NaviShape s;
		if (navicust_shape(v, &s) && s.color == p.color) return v;
	}
	return 0;
}

/* What the next pull paid so is (nothing given) */
static void roll(void) {
	uint32_t was = rng_state();
	uint8_t navi[LIB_ALLIES];
	int all, left = to_find(navi, &all);
	rng_seed(lib_pull_seed(PV.pay));
	PV.kind = lib_pull_kind(PV.pay, left, rng_range(0, 99));
	if (PV.kind == PULL_ALLY) PV.id = navi[rng_range(0, left - 1)];
	if (PV.kind == PULL_PROGRAM && (PV.id = find_program()) == 0) PV.kind = PULL_CHIP;
	if (PV.kind == PULL_CHIP) {
		/* (better than the net's own finds, half of them better again) */
		char code;
		PV.id = roll_chip(run.depth, rng_range(1, 2), &code);
		code = loot_fit_code(PV.id, code, false);
		PV.code = code == '*' ? 26 : code - 'A';
	}
	rng_restore(was);
}

static void give(void) {
	if (PV.kind == PULL_CHIP) game_call_ret(BN6_GIVE_CHIPS, (uint32_t)PV.id, (uint32_t)PV.code, 1, NULL);
	else if (PV.kind == PULL_PROGRAM) { board_give_program(PV.id); programs_from_game(); }
	else {
		lib_recruit(PV.id);
		PV.seated = lib_in_team(PV.id);
		/* (his Cross or Soul, as his fall as a guardian gives it) */
		int g = lib_mate_cross(PV.id);
		powers_after_boss(g ? g : lib_mate_team(PV.id) ? GUARDIAN_TEAM_FIRST + PV.id - MATE_PROTOMAN : GUARDIAN_OLDER_FIRST + PV.id - MATE_COLONEL);
	}
	lib_pulled(PV.kind);
}

static void pull(void) {
	if (!pay()) { audio_sfx(SFX_ERROR); return; }
	roll();
	give();
	if (emu_debug_on()) fprintf(stderr, "pull %d: kind %d, %d code %d, next ally in %d\n", run.lib_pulls, PV.kind, PV.id, PV.code, PULL_SURE - run.lib_dry);
	PV.step = PULL_TURN;
	PV.turn = 0;
	audio_sfx(SFX_CHARGE_START);
}

bool director_pull_shown(void) { return PV.shown; }

void director_pull_shut(void) { PV.shown = false; PV.hush = 0; }

uint32_t director_pull_after(uint32_t keys) {
	PV.hush &= keys;
	return keys & ~PV.hush;
}

static void ask_keys(uint32_t now) {
	if (now & (KEY_UP | KEY_DOWN)) { PV.pay = !PV.pay; audio_sfx(SFX_CURSOR); }
	else if (now & KEY_A) pull();
	else if (now & KEY_B) { PV.shown = false; PV.hush = PV.was; audio_sfx(SFX_DESC_CLOSE); }
}

void director_pull_keys(uint32_t keys) {
	if (!PV.shown) return;
	uint32_t now = keys & ~PV.was;
	PV.was = keys;
	++PV.t;
	if (PV.step == PULL_TURN) {
		if (++PV.turn < PULL_TURN_FRAMES && !(now & (KEY_A | KEY_B))) return;
		PV.step = PULL_GOT;
		PV.turn = 0;
		audio_sfx(PV.kind == PULL_ALLY ? SFX_REVEAL : SFX_GOT);
	} else if (PV.step == PULL_GOT) {
		if (++PV.turn < 12 || !(now & (KEY_A | KEY_B))) return;
		PV.step = PULL_ASK;
		counts();
		audio_sfx(SFX_SELECT);
	} else ask_keys(now);
}

void director_pull_describe(FILE *f) {
	if (!run_liberation()) return;
	fprintf(f, "libmission %d\nliballies %d\nlibpulls %d\nlibteamset", lib_depth_mission(run.depth), lib_recruits(), run.lib_pulls);
	for (int i = 0; i < LIB_TEAM_MATES; ++i) fprintf(f, "%s%s", i ? "," : " ", run.lib_team[i] ? lib_navi_name(run.lib_team[i]) : "-");
	fputc('\n', f);
	static const char *const steps[] = { "ask", "turn", "got" }, *const kinds[] = { "ally", "chip", "program" };
	if (PV.shown) fprintf(f, "pull %s pay %s cost %d free %d left %d\n", steps[PV.step], PV.pay ? "bugfrags" : "zenny", PV.cost[PV.pay], PV.free, PV.left);
	if (PV.shown && PV.step == PULL_GOT) fprintf(f, "pulled %s %d\n", kinds[PV.kind], PV.id);
}
