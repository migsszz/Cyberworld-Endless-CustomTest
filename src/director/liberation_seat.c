/* The Liberation mode's team on a board (lib_seats.h; docs/game/liberation/mode.md, The
 * team). The player's team is up to five from the first mission, where a
 * board's generator seats as many as BN5's own team of its stage: the rest
 * take the nearest clean panels to the start once the board is made, and
 * its par is planned again with them. On the board a teammate can change
 * places with one on the bench: the other takes his panel and his turn as
 * it stands, each keeps the HP he has for the whole mission, and the place
 * of one deleted stays empty. */
#include "lib_seats.h"

#include <stdio.h>
#include <string.h>

#include "debug.h"
#include "director_jobs.h"
#include "flags.h"
#include "layer_objs.h"
#include "director_save.h"
#include "director_state.h"
#include "lib_mode.h"
#include "liberation.h"
#include "liberation_plan.h"
#include "liberation_state.h"
#include "liberation_team.h"
#include "player_body.h"

_Static_assert(LIB_HELD == LIB_EVERY && MATE_CUSTOM == LIB_CUSTOM_NAVI && LIB_TEAM == LIB_TEAM_MATES + 1, "the board's allies are the mode's");

/* ---- as the board is made ---- */

/* The nearest clean panel to the start with no Navi on it, by the walk over
 * clean panels: one out of every unit's reach first, else any */
static bool free_panel(int *bx, int *by) {
	static uint8_t seen[MAP_H][MAP_W];
	static uint16_t queue[MAP_W * MAP_H];
	memset(seen, 0, sizeof seen);
	int head = 0, tail = 0, risky = -1;
	queue[tail++] = (uint16_t)(LB.b.start_y * MAP_W + LB.b.start_x);
	seen[LB.b.start_y][LB.b.start_x] = 1;
	while (head < tail) {
		int at = queue[head++], x = at % MAP_W, y = at / MAP_W;
		if (lib_mate_at(&LB.b, x, y) < 0) {
			if (!lib_threat(&LB.b, x, y)) { *bx = x; *by = y; return true; }
			if (risky < 0) risky = at;
		}
		static const int8_t to[4][2] = { { 1, 0 }, { 0, 1 }, { -1, 0 }, { 0, -1 } };
		for (int d = 0; d < 4; ++d) {
			int nx = x + to[d][0], ny = y + to[d][1];
			if (nx < 0 || ny < 0 || nx >= MAP_W || ny >= MAP_H || seen[ny][nx] || LB.b.kind[ny][nx] != LIB_CLEAN) continue;
			seen[ny][nx] = 1;
			queue[tail++] = (uint16_t)(ny * MAP_W + nx);
		}
	}
	if (risky < 0) return false;
	*bx = risky % MAP_W;
	*by = risky / MAP_W;
	return true;
}

void lib_seat_rest(void) {
	uint8_t own[LIB_TEAM_MATES];
	int n = run_liberation() ? lib_board_team(own) : 0, before = LB.b.team.n;
	for (int i = 0; i < n; ++i) {
		bool on = !lib_navi_there(own[i]);
		for (int k = 1; k < LB.b.team.n; ++k) on |= LB.b.team.navi[k] == own[i];
		int x, y, k = LB.b.team.n;
		if (on || k >= LIB_TEAM || !free_panel(&x, &y) || !lib_team_seat(own[i])) continue;
		LB.b.mate[k] = (LibMate){ (uint8_t)x, (uint8_t)y, false };
	}
	if (LB.b.team.n == before) return;
	lib_plan_par(&LB.b);
	if (emu_debug_on()) fprintf(stderr, "liberation team: %d Navis seated of %d, %d by the board, par %d\n", LB.b.team.n, n + 1, before, LB.b.par);
}

void lib_mission_told(void) {
	flag_set(LAYER_EXIT_OPEN_FLAG);
	JobMission m = { LB.phase, LB.b.par, LB.op, 0 };
	for (int k = 1; k < LB.b.team.n; ++k) m.lost += LB.b.mate[k].out;
	for (int i = 0; i < LIB_HELD; ++i) m.lost += LB.bench[i] < 0;
	home_jobs_liberation(JOBS_MISSION, &m);
}

/* ---- a change asked in the PET ---- */

static uint8_t wanted[LIB_TEAM];   /* by place, MegaMan's unused */
static bool due;

bool lib_seats_open(void) { return run_liberation() && lib_on(); }

/* A Navi benched after his move has had it: until the phase ends he brings
 * it along to whichever place he takes (BENCH_ACTED beside his HP, for
 * LB.bench_phase alone), so no one moves twice in a phase */
#define BENCH_ACTED 0x4000

static void bench_phase_now(void) {
	if (LB.bench_phase == LB.phase) return;
	for (int i = 0; i < LIB_HELD; ++i)
		if (LB.bench[i] > 0) LB.bench[i] &= ~BENCH_ACTED;
	LB.bench_phase = (int16_t)LB.phase;
}

int lib_seats_left(int navi) {
	int k = lib_ally_index(navi);
	return k < 0 ? 0 : LB.bench[k] < 0 ? -1 : LB.bench[k] & ~BENCH_ACTED;
}

bool lib_seats_fits(int k, int navi) {
	int i = lib_ally_index(navi);
	bool acted = i >= 0 && LB.bench_phase == LB.phase && LB.bench[i] > 0 && (LB.bench[i] & BENCH_ACTED);
	for (int j = 1; j < LB.b.team.n; ++j) acted |= LB.b.team.navi[j] == navi && LB.mate[j].acted;
	return k != LB.in_play || !acted;
}

void lib_seats_want(const uint8_t navi[LIB_TEAM]) {
	memcpy(wanted, navi, sizeof wanted);
	due = true;
}

/* Place `k`'s Navi and the bench's `navi` change places */
static void relieve(int k, int navi) {
	int old = LB.b.team.navi[k], at = lib_ally_index(old), now = lib_ally_index(navi);
	bench_phase_now();
	if (at >= 0) LB.bench[at] = (int16_t)(LB.mate[k].hp | (LB.mate[k].acted ? BENCH_ACTED : 0));
	int hp = LB.bench[now] & ~BENCH_ACTED;
	bool acted = LB.bench[now] & BENCH_ACTED;
	LB.bench[now] = 0;
	lib_team_change(k, navi, hp);
	LB.mate[k].acted |= acted;
	/* (the team the run keeps: his place there too) */
	uint8_t team[LIB_TEAM_MATES];
	int n = lib_team_set(team);
	for (int i = 0; i < n; ++i)
		if (team[i] == old) { lib_team_put(i, navi); break; }
	if (emu_debug_on()) fprintf(stderr, "liberation team: %s in for %s, HP %d\n", lib_navi_name(navi), lib_navi_name(old), LB.mate[k].hp);
}

void lib_seats_frame(void) {
	if (!due) return;
	due = false;
	if (!lib_seats_open()) return;
	bool changed = false;
	/* (gone through once more a place: one wanted in another's leaves his
	 * own first) */
	for (int step = 1; step < LB.b.team.n * LB.b.team.n; ++step) {
		int k = step % LB.b.team.n, navi = wanted[k], i = lib_ally_index(navi);
		if (!k || navi == LB.b.team.navi[k] || LB.b.mate[k].out || i < 0 || LB.bench[i] < 0 || !lib_recruited(navi) || !lib_seats_fits(k, navi)) continue;
		bool on = false;
		for (int j = 1; j < LB.b.team.n; ++j) on |= LB.b.team.navi[j] == navi;
		if (on) continue;
		relieve(k, navi);
		changed = true;
	}
	if (!changed) return;
	/* (their bodies come with the map, entered again where he stands) */
	lib_team_dress(D.objs.lib_body);
	player_body(LB.in_play ? LB.mate[LB.in_play].sprite : -1);
	for (int k = 0; k < LB.b.team.n; ++k) lib_mate_world(k, &LB.mate[k].wx, &LB.mate[k].wy);
	layer_reenter(false);
	lib_camera_mend();
}
