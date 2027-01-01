/* lib_team_screen.h. */
#include "lib_team_screen.h"

#include <string.h>

#include "audio.h"
#include "buttons.h"
#include "platform.h"
#include "lib_seats.h"
#include "liberation_state.h"
#include "liberation_team.h"
#include "run.h"

LibTeamView TV = { .taken = -1 };

/* The bench's rows after the places: every ally recruited in no place */
static void bench_rows(void) {
	TV.n = TV.places;
	for (int k = 0; k < LIB_ALLIES; ++k) {
		int navi = lib_ally_navi(k);
		bool seated = false;
		for (int i = 0; i < TV.places; ++i) seated |= TV.navi[i] == navi;
		if (seated || !lib_recruited(navi) || !lib_navi_there(navi)) continue;
		TV.navi[TV.n] = (uint8_t)navi;
		TV.left[TV.n++] = (int16_t)(TV.board ? lib_seats_left(navi) : 0);
	}
}

static void rows(void) {
	memset(TV.navi, 0, sizeof TV.navi);
	memset(TV.left, 0, sizeof TV.left);
	if (TV.board) {
		TV.places = LB.b.team.n - 1;
		for (int i = 0; i < TV.places; ++i) {
			TV.navi[i] = LB.b.team.navi[i + 1];
			TV.left[i] = (int16_t)(LB.b.mate[i + 1].out ? -1 : LB.mate[i + 1].hp);
		}
	} else {
		TV.places = LIB_TEAM_MATES;
		lib_team_set(TV.navi);
	}
	bench_rows();
}

void lib_team_screen_open(void) {
	memset(&TV, 0, sizeof TV);
	TV.shown = true;
	TV.taken = -1;
	TV.board = lib_seats_open();
	TV.act = TV.board ? LB.b.act : (run.depth - 1) % CYCLE_LAYERS / 3;
	rows();
	audio_sfx(SFX_SELECT);
}

bool lib_team_screen_shown(void) { return TV.shown; }

static void shut(void) {
	if (TV.board && TV.changed) {
		uint8_t want[LIB_TEAM] = { MATE_MEGAMAN };
		memcpy(want + 1, TV.navi, (size_t)TV.places);
		lib_seats_want(want);
	}
	TV.shown = false;
	TV.letting_go = true;
	audio_sfx(SFX_DESC_CLOSE);
}

/* Whether rows a and b can trade: not two of the bench, and on a board a
 * place with a Navi standing and one of the bench not deleted */
static bool tradable(int a, int b) {
	if (a > b) { int t = a; a = b; b = t; }
	if (a == b || a >= TV.places || (!TV.navi[a] && !TV.navi[b])) return false;
	return !TV.board || (b >= TV.places && TV.left[a] >= 0 && TV.left[b] >= 0 && lib_seats_fits(a + 1, TV.navi[b]));
}

static void trade(int a, int b) {
	if (a > b) { int t = a; a = b; b = t; }
	uint8_t navi = TV.navi[a];
	int16_t left = TV.left[a];
	TV.navi[a] = TV.navi[b];
	TV.left[a] = TV.left[b];
	TV.navi[b] = navi;
	TV.left[b] = left;
	TV.changed = true;
	if (TV.board) return;
	/* (the run's own, no hole in it: read back) */
	lib_team_put(a, TV.navi[a]);
	rows();
}

static void take(void) {
	if (TV.taken == TV.cursor) { TV.taken = -1; audio_sfx(SFX_CANCEL); return; }
	if (TV.taken >= 0) {
		if (!tradable(TV.taken, TV.cursor)) { audio_sfx(SFX_ERROR); return; }
		trade(TV.taken, TV.cursor);
		TV.taken = -1;
		audio_sfx(SFX_CONFIRM);
		return;
	}
	/* (one with someone to trade with) */
	bool any = false;
	for (int r = 0; r < TV.n; ++r) any |= tradable(TV.cursor, r);
	if (any) TV.taken = TV.cursor;
	audio_sfx(any ? SFX_SELECT : SFX_ERROR);
}

static void keys(void) {
	int to = TV.cursor;
	if (btn_repeat(BTN_DOWN)) to = (to + 1) % TV.n;
	else if (btn_repeat(BTN_UP)) to = (to + TV.n - 1) % TV.n;
	if (to != TV.cursor) { TV.cursor = to; audio_sfx(SFX_CURSOR); }
	if (TV.cursor < TV.first) TV.first = TV.cursor;
	if (TV.cursor >= TV.first + TEAM_ROWS_SHOWN) TV.first = TV.cursor - TEAM_ROWS_SHOWN + 1;
	if (btn_pressed(BTN_A)) take();
	else if (btn_pressed(BTN_B) && TV.taken >= 0) { TV.taken = -1; audio_sfx(SFX_CANCEL); }
	else if (btn_pressed(BTN_B | BTN_START)) shut();
}

bool lib_team_screen_update(void) {
	if (!TV.shown) {
		if (TV.letting_go && btn_held(BTN_A | BTN_B | BTN_START)) return true;
		TV.letting_go = false;
		return false;
	}
	/* (its first frame's keys are the ones that opened it) */
	if (TV.t++ > 0 && TV.n) keys();
	else if (!TV.n && TV.t > 1 && btn_pressed(BTN_A | BTN_B | BTN_START)) shut();
	return true;
}

void lib_team_screen_shut(void) { TV.shown = TV.letting_go = false; }

void lib_team_screen_describe(FILE *f) {
	if (!TV.shown) return;
	fprintf(f, "libteam");
	for (int i = 0; i < TV.places; ++i) fprintf(f, "%s%s", i ? "," : " ", TV.navi[i] ? lib_navi_name(TV.navi[i]) : "-");
	fprintf(f, "%s\nlibbench", TV.places ? "" : " none");
	for (int i = TV.places; i < TV.n; ++i) fprintf(f, "%s%s", i > TV.places ? "," : " ", lib_navi_name(TV.navi[i]));
	fprintf(f, "%s\nlibteamrow %d taken %d\n", TV.n > TV.places ? "" : " none", TV.cursor, TV.taken);
}
