/* lib_mode.h. */
#include "lib_mode.h"

#include <string.h>

#include "economy.h"

#define MISSIONS 6           /* a cycle's: one an act, the Nest none */
#define BN5_ALLIES 12        /* ... by BN5's own numbers, 1 on */
#define CROSS_ALLY 0x21      /* ... then HeatMan's on (liberation_board.h, MATE_HEATMAN) */

int lib_mission_depth(int mission) {
	int k = mission < 1 ? 0 : mission - 1;
	return k / MISSIONS * CYCLE_LAYERS + k % MISSIONS * 3 + 2;
}

int lib_depth_mission(int depth) {
	int m = 1;
	while (lib_mission_depth(m) < depth) ++m;
	return m;
}

int lib_ally_index(int navi) {
	if (navi >= 1 && navi <= BN5_ALLIES) return navi - 1;
	if (lib_custom_slot(navi) >= 0) return LIB_ALLIES + lib_custom_slot(navi);
	int k = navi - CROSS_ALLY + BN5_ALLIES;
	return k >= BN5_ALLIES && k < LIB_ALLIES ? k : -1;
}

int lib_ally_navi(int index) {
	if (index < 0 || index >= LIB_EVERY) return 0;
	if (index >= LIB_ALLIES) return LIB_CUSTOM_NAVI + index - LIB_ALLIES;
	return index < BN5_ALLIES ? index + 1 : CROSS_ALLY + index - BN5_ALLIES;
}

static bool in(uint32_t set, int navi) {
	int k = lib_ally_index(navi);
	return k >= 0 && (set >> k & 1);
}

bool lib_recruited(int navi) { return in(run.lib_allies, navi); }

int lib_recruits(void) {
	int n = 0;
	for (int k = 0; k < LIB_EVERY; ++k) n += run.lib_allies >> k & 1;
	return n;
}

static int copy_team(const uint8_t from[LIB_TEAM_MATES], uint8_t navi[LIB_TEAM_MATES]) {
	int n = 0;
	memset(navi, 0, LIB_TEAM_MATES);
	for (int i = 0; i < LIB_TEAM_MATES; ++i)
		if (from[i]) navi[n++] = from[i];
	return n;
}

int lib_team_set(uint8_t navi[LIB_TEAM_MATES]) { return copy_team(run.lib_team, navi); }

static int place_of(int navi) {
	for (int i = 0; i < LIB_TEAM_MATES; ++i)
		if (navi && run.lib_team[i] == navi) return i;
	return -1;
}

bool lib_in_team(int navi) { return place_of(navi) >= 0; }

void lib_team_put(int place, int navi) {
	if (place < 0 || place >= LIB_TEAM_MATES || (navi && !lib_recruited(navi))) return;
	int from = place_of(navi);
	if (from >= 0) run.lib_team[from] = run.lib_team[place];
	run.lib_team[place] = (uint8_t)navi;
	uint8_t kept[LIB_TEAM_MATES];
	copy_team(run.lib_team, kept);
	memcpy(run.lib_team, kept, sizeof kept);
}

void lib_recruit(int navi) {
	int k = lib_ally_index(navi);
	if (k < 0 || lib_recruited(navi)) return;
	run.lib_allies |= 1u << k;
	uint8_t team[LIB_TEAM_MATES];
	int n = lib_team_set(team);
	if (n < LIB_TEAM_MATES) lib_team_put(n, navi);
}

int lib_custom_slot(int navi) { return navi >= LIB_CUSTOM_NAVI && navi < LIB_CUSTOM_NAVI + LIB_CUSTOMS ? navi - LIB_CUSTOM_NAVI : -1; }

uint32_t lib_custom_id(int navi) {
	int k = lib_custom_slot(navi);
	return k < 0 ? 0 : run.lib_custom[k];
}

int lib_custom_command(int navi) {
	int k = lib_custom_slot(navi);
	return k < 0 ? 0 : run.lib_command[k];
}

/* the slot with number `id`: 0 the first free */
static int slot_with(uint32_t id) {
	for (int k = 0; k < LIB_CUSTOMS; ++k)
		if (run.lib_custom[k] == id) return k;
	return -1;
}

int lib_custom_navi(uint32_t id) {
	int k = id ? slot_with(id) : -1;
	return k < 0 ? 0 : LIB_CUSTOM_NAVI + k;
}

bool lib_custom_room(void) { return slot_with(0) >= 0; }

int lib_recruit_custom(uint32_t id, int command) {
	int navi = lib_custom_navi(id), k = slot_with(0);
	if (navi || !id || k < 0) return navi;
	run.lib_custom[k] = id;
	run.lib_command[k] = (uint8_t)command;
	lib_recruit(LIB_CUSTOM_NAVI + k);
	return LIB_CUSTOM_NAVI + k;
}

void lib_board_note(void) {
	run.lib_board = run.lib_allies;
	memcpy(run.lib_made, run.lib_team, sizeof run.lib_made);
}

int lib_board_team(uint8_t navi[LIB_TEAM_MATES]) { return copy_team(run.lib_made, navi); }

bool lib_board_ally(int navi) { return in(run.lib_board, navi); }

/* ---- the pull ---- */

/* The costs: zenny by the depth's own money, as every price is, BugFrags
 * flat, which come as slowly late as early. (The economy's own figures are
 * docs/game/economy/index.md's: a request's pay is a pull's worth.) */
int lib_pull_cost(int pay, int depth) {
	if (pay == PULL_BUGFRAGS) return 10;
	int z = econ_payout(ECON_REQUEST, depth, 0) * 3 / 4;
	return z < 300 ? 300 : (z + 50) / 100 * 100;
}

int lib_pulls_free(void) { return run.lib_pulls < PULL_FREE ? PULL_FREE - run.lib_pulls : 0; }

/* BugFrags, rarer, look for programs, as BN6's own BugFrag trader's
 * counters are; zenny for chips */
void lib_pull_odds(int pay, int left, int odds[PULL_KINDS]) {
	odds[PULL_ALLY] = left > 0 ? 30 : 0;
	odds[PULL_PROGRAM] = pay == PULL_BUGFRAGS ? 45 : 20;
	odds[PULL_CHIP] = 100 - odds[PULL_ALLY] - odds[PULL_PROGRAM];
}

uint32_t lib_pull_seed(int pay) {
	return run.seed ^ 0x50554C4Cu ^ (uint32_t)(run.lib_pulls + 1) * 2654435761u ^ (uint32_t)pay * 40503u;   /* "PULL" */
}

bool lib_pull_sure(int left) { return left > 0 && (!run.lib_pulls || run.lib_dry >= PULL_SURE - 1); }

int lib_pull_kind(int pay, int left, int roll) {
	if (lib_pull_sure(left)) return PULL_ALLY;
	int odds[PULL_KINDS];
	lib_pull_odds(pay, left, odds);
	return roll < odds[PULL_ALLY] ? PULL_ALLY : roll < odds[PULL_ALLY] + odds[PULL_CHIP] ? PULL_CHIP : PULL_PROGRAM;
}

void lib_pulled(int kind) {
	if (run.lib_pulls < UINT16_MAX) ++run.lib_pulls;
	run.lib_dry = (uint8_t)(kind == PULL_ALLY ? 0 : run.lib_dry < 200 ? run.lib_dry + 1 : run.lib_dry);
}
