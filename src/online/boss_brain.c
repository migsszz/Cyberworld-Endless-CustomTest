/* boss_brain.h */
#include "boss_brain.h"

#include <stdbool.h>
#include <stdlib.h>

#include "bn6.h"
#include "bn6_ai.h"
#include "bn6_link.h"
#include "bn6_panels.h"
#include "crossmod_kit.h"
#include "crossmod_strike.h"
#include "emu.h"
#include "hook.h"

#define ACTORS      32
#define WARPS_LEAST 2        /* between two attacks, */
#define WARPS_MORE  3        /* ... and up to so many more */
#define FIRST       60       /* iterations before he does anything */
#define CHARGED     2        /* BN6_AI_CHARGE: the move is ready */
#define LET_GO      2        /* iterations B is up for it to be seen */
#define ROOM        0x10u        /* BN6_PANEL_FLAGS, as crossmod_blows.c has them */
#define ANYONE      0x0F800000u

static struct {
	uint32_t next, seed, up;
	int warps, turn, moves;
	bool lined, strikes;     /* he is in the other's row; an attack is next */
	RivalWay w;
} B;

static uint32_t dice(uint32_t n) { return ((B.seed = B.seed * 1103515245u + 12345u) >> 16) % n; }
static int some_warps(void) { return WARPS_LEAST + (int)dice(WARPS_MORE); }

void boss_brain_begin(const RivalWay *way) {
	B = (__typeof__(B)){ .next = FIRST, .seed = way->who, .w = *way };
	B.warps = some_warps();
}

int boss_brain_moves(void) { return B.moves; }

static uint32_t panel(int x, int y) { return BN6_FIELD_PANELS + (uint32_t)(y * BN6_FIELD_COLUMNS + x) * BN6_PANEL_SIZE; }

/* whether he may warp to (x, y): his side's, whole, and nobody on it */
static bool free_at(int x, int y) {
	const uint32_t p = panel(x, y);
	return hook_read8(p + BN6_PANEL_ALLIANCE) == B.w.side && hook_read8(p + BN6_PANEL_TYPE) > BN6_PANEL_HOLE && (hook_read32(p + BN6_PANEL_FLAGS) & (ROOM | ANYONE)) == ROOM;
}

/* whom he is after: the foe nearest his row, 0 nobody */
static uint32_t other(int y) {
	uint32_t best = 0;
	int least = 4;
	for (uint32_t i = 0; i < ACTORS; ++i) {
		const uint32_t o = BN6_T1_OBJECTS + i * BN6_T1_SIZE;
		if (!(hook_read8(o) & 1) || hook_read8(o + BN6_T1_ALLIANCE) == B.w.side || !hook_read16(o + BN6_T1_HP)) continue;
		const int row = hook_read8(o + BN6_T1_PANEL_Y), far = abs(row - y);
		if (row >= 1 && row <= 3 && far < least) { least = far; best = o; }
	}
	return best;
}

/* a move asked for, which B let go begins */
static bool asked(int move, int x, int y) {
	kit_boss_next(move, x, y);
	B.moves |= 1 << move;
	return true;
}

/* to a free panel of his side, in row `row` where there is one and 0 is not asked; false where he can only stay */
static bool warps(int row) {
	int8_t to[18][2];
	int n = 0;
	for (int only = row ? 1 : 0; only >= 0 && !n; --only)
		for (int i = 0; i < 18; ++i)
			if ((!only || i / 6 + 1 == row) && free_at(i % 6 + 1, i / 6 + 1)) { to[n][0] = (int8_t)(i % 6 + 1); to[n++][1] = (int8_t)(i / 6 + 1); }
	if (!n) return false;
	const uint32_t k = dice((uint32_t)n);
	return asked(B.w.nmoves - 1, to[k][0], to[k][1]);
}

static const CrossmodStrike *move_at(int i) { return B.w.moves[i] ? crossmod_strike((CrossmodCharged)B.w.moves[i]) : NULL; }

/* (the one star, which he calls down between two warps) */
static bool lone(const CrossmodStrike *s) { return s && s->act == STRIKE_FALLS && !s->many; }

/* the next of his version's attacks: the one star he calls as he warps is not among them */
static int attack(void) {
	for (int i = 0; i < CROSSMOD_BOSS; ++i) {
		const int k = B.turn++ % (B.w.nmoves - 1);
		const CrossmodStrike *s = move_at(k);
		if (s && !lone(s)) return k;
	}
	return 0;
}

/* ... the one star, -1 where he has none */
static int lone_star(void) {
	for (int i = 0; i < B.w.nmoves - 1; ++i) if (lone(move_at(i))) return i;
	return -1;
}

/* an attack begun at the foe on (fx, fy), he in column `x` and row `y` */
static bool strikes(int move, int x, int y, int fx, int fy) {
	const CrossmodStrike *s = move_at(move);
	if (!s || s->act != STRIKE_CIRCLES) return asked(move, fx, fy);
	/* (a moon's nearest column: before him, with two more past it) */
	const int least = B.w.side ? 3 : x + 1, most = B.w.side ? x - 1 : 4;
	return least <= most && asked(move, least + (int)dice((uint32_t)(most - least + 1)), y);
}

/* what he does next: false where there is nothing to ask for */
static bool decides(uint32_t he) {
	const int x = hook_read8(he + BN6_T1_PANEL_X), y = hook_read8(he + BN6_T1_PANEL_Y), star = lone_star();
	const uint32_t foe = other(y);
	if (!foe) return false;
	const int fx = hook_read8(foe + BN6_T1_PANEL_X), fy = hook_read8(foe + BN6_T1_PANEL_Y);
	if (B.warps > 0) {
		/* (a star after every other warp or so) */
		if (B.strikes && star >= 0 && dice(2)) { B.strikes = false; return asked(star, fx, fy); }
		B.strikes = true;
		--B.warps;
		return warps(0);
	}
	if (!B.lined && y != fy) { B.lined = true; if (warps(fy)) return true; }
	B.lined = B.strikes = false;
	B.warps = some_warps();
	return strikes(attack(), x, y, fx, fy);
}

uint16_t boss_brain(uint32_t he, uint32_t tick) {
	if (tick < B.up) return 0;
	/* (acting, or struck: the time he stands begins as he does again) */
	if (hook_read8(he + BN6_T1_ACTION) != BN6_MEGAMAN_READY) { B.next = tick + (uint32_t)(B.lined ? LET_GO : B.w.idle); return 0; }
	if (tick < B.next) return 0;
	if (hook_read8(hook_read32(he + BN6_T1_AI_DATA) + BN6_AI_CHARGE) < CHARGED) return KEY_B;
	if (!decides(he)) { B.next = tick + (uint32_t)B.w.idle; B.up = 0; return KEY_B; }
	B.up = tick + LET_GO;
	return 0;
}
