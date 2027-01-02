/* title_moves.h. Numbers: a hit's damage at the Attack a run begins with, 1,
 * and what each Attack past it adds, times the blows where they are always as
 * many (the wheel's three as it passes through); each the routine's own that strikes it
 * (crossmod_install.c, crossmod_attacks.c; docs/game/meta/custom-crosses.md). */
#include "title_moves.h"

#include <SDL.h>

#include "buttons.h"
#include "controls_prompt.h"
#include "crossmod_chips.h"
#include "crossmod_strike.h"
#include "gfx.h"
#include "lib_body.h"
#include "liberation_board.h"
#include "pet_look.h"

#define ROW_H 28
#define HEAD_H 10     /* the column's name, over the rows */
#define MOST 4

typedef struct { uint32_t button; const char *name, *how; int power, each, hits; } Move;

static const Move buster = { BTN_B, "Buster", "PRESS", 1, 1, 1 };
/* (by CrossmodCharged; the first MegaMan's own) */
static const Move charged[] = {
	[CROSSMOD_SHOT] = { BTN_B, "Charged shot", "HOLD", 10, 10, 1 },
	[CROSSMOD_SLASH] = { BTN_B, "Saber slash", "HOLD: 2 PANELS", 80, 20, 1 },
	[CROSSMOD_SHOOTING] = { BTN_B, "Shooting Buster", "HOLD: EACH SHOT", 5, 5, 1 },
	[CROSSMOD_ROLLING] = { BTN_B, "Hell's Rolling", "HOLD: EACH HIT", 10, 10, 1 },
	[CROSSMOD_BUBBLER] = { BTN_B, "Bubbler", "HOLD: SPLASHES", 30, 10, 1 },
	[CROSSMOD_WAVE] = { BTN_B, "Poison wave", "HOLD: POISONS", 8, 8, 1 },
};
static const Move held_rolling = { BTN_A, "Hell's Rolling", "HOLD NULL CHIP", 20, 3, 3 };
static const Move held_burst = { BTN_A, "Cannon burst", "HOLD NULL CHIP", 90, 10, 1 };
/* (his own, crossmod_kit.c's: the three slashes and the charged one, and his shield thrown) */
static const Move held_combo = { BTN_A, "Saber combo", "HOLD SWORD, x4", 240, 72, 1 };
static const Move held_shield = { BTN_B, "Shield", "+ BACK, THEN B", 20, 10, 1 };
static const Move held_sword = { BTN_A, "Double slash", "HOLD SWORD CHIP", 65, 15, 2 };

/* The games' own: BN6's as it has them played (navi_played.h, each power the table's at 0x080212D4), BN5's as it has them
 * (navi_powers5.h, each power its group's at Attack 1); one whose place a hack gave another has the hack's, by no name of ours */
static const struct { int navi; Move of[3]; } theirs[] = {
	{ MATE_HEATMAN, { { BTN_B, "Flame", "HOLD: WIDENS", 40, 20, 1 } } },
	{ MATE_ELECMAN, { { BTN_B, "Thunder", "HOLD: SEEKS FOE", 60, 20, 1 } } },
	{ MATE_SLASHMAN, { { BTN_B, "Claws", "HOLD: ALL ROWS", 20, 10, 1 } } },
	{ MATE_ERASEMAN, { { BTN_B, "Scythe", "HOLD: 2 AHEAD", 70, 20, 1 } } },
	{ MATE_CHARGEMAN, { { BTN_B, "Train", "HOLD: EACH CAR", 30, 10, 1 }, { BTN_A, "Chip charge", "HOLD FIRE CHIP", 0, 0, 1 } } },
	{ MATE_PROTOMAN, { { BTN_B, "Wide slash", "HOLD", 80, 20, 1 }, { BTN_A, "Step slash", "HOLD SWORD CHIP", 0, 0, 1 }, { BTN_B, "Reflect", "+ BACK", 0, 0, 1 } } },
	{ MATE_GYROMAN, { { BTN_B, "Tornado", "HOLD", 20, 0, 1 }, { BTN_B, "Gatling", "OVER A HOLE", 1, 1, 1 } } },
	{ MATE_SEARCHMAN, { { BTN_B, "Scope gun", "HOLD", 10, 0, 5 } } },
	{ MATE_NAPALMMAN, { { BTN_B, "Fire vulcan", "HOLD: FIRES ON", 5, 0, 1 }, { BTN_A, "Chip charge", "HOLD FIRE CHIP: x2", 0, 0, 1 } } },
	{ MATE_MAGNETMAN, { { BTN_B, "Magnet ball", "HOLD", 40, 0, 1 }, { BTN_A, "Chip charge", "HOLD ELEC CHIP: x2", 0, 0, 1 } } },
	{ MATE_MEDDY, { { BTN_B, "Capsule", "HOLD: 3 AHEAD", 80, 0, 1 } } },
	{ MATE_COLONEL, { { BTN_B, "Screen Divide", "HOLD: SEEKS FOE", 50, 0, 1 } } },
	{ MATE_SHADOWMAN, { { BTN_B, "Shuriken", "HOLD: SEEKS FOE", 60, 0, 1 }, { BTN_B, "Decoy", "+ BACK", 0, 0, 1 } } },
	{ MATE_NUMBERMAN, { { BTN_B, "Dice bomb", "HOLD: xROLL, 3 AHEAD", 10, 0, 1 } } },
	{ MATE_TOMAHAWKMAN, { { BTN_B, "Axe throw", "HOLD: FLIES BACK", 60, 0, 1 }, { BTN_A, "Chip charge", "HOLD WOOD CHIP: x2", 0, 0, 1 } } },
	{ MATE_KNIGHTMAN, { { BTN_B, "Wrecking ball", "HOLD: ALL AROUND", 80, 0, 1 } } },
	{ MATE_TOADMAN, { { BTN_B, "Ambush", "HOLD: AT A FOE", 100, 0, 1 }, { BTN_A, "Chip charge", "HOLD AQUA CHIP: x2", 0, 0, 1 } } },
};
static const Move hacks = { BTN_B, "Charged shot", "HOLD", 0, 0, 1 };

static const Move *moves_of_navi(int navi) {
	if (lib_mate_cross(navi) && !lib_body_played(navi)) return NULL;
	for (size_t k = 0; k < sizeof theirs / sizeof *theirs; ++k)
		if (theirs[k].navi == navi) return theirs[k].of;
	return NULL;
}

const char *title_moves_charged(int navi) {
	const Move *of = moves_of_navi(navi);
	return of ? of->name : hacks.name;
}

/* a chip he holds as his mod has it, and his special: each `how` kept in `said` */
static int own_moves(Move *out, const Crossmod *m, char said[32]) {
	int n = 0, base = 0, rate = 0;
	if (m->chips == CROSSMOD_HELD_ELEMENT) {
		const CrossmodHold *h = crossmod_hold(m->holds.row);
		const CrossmodStrike *s = crossmod_strike(h->strike);
		crossmod_hold_how(&m->holds, said, 32);
		if (s) { base = s->base; rate = s->rate; }
		else if (h->chip) { base = h->base; rate = h->rate; }
		out[n++] = (Move){ BTN_A, h->name, said, base || rate ? base + rate : 0, rate, 1 };
	}
	crossmod_special_power(m->special, (CrossmodCharged)m->boss[CROSSMOD_ON_LEFT], &base, &rate);
	if (m->special != CROSSMOD_NO_SPECIAL && !crossmod_shields(m))
		out[n++] = (Move){ BTN_B, crossmod_special_name(m->special, (CrossmodCharged)m->boss[CROSSMOD_ON_LEFT]), m->special == CROSSMOD_OWN_SPECIAL ? "+ BACK" : "+ BACK, IF HIT", base + rate, rate, 1 };
	return n;
}

/* one of the games' */
static int navi_moves(Move out[MOST], int navi) {
	const Move *of = moves_of_navi(navi);
	int n = 0;
	if (navi != MATE_NAPALMMAN || !of) out[n++] = buster;   /* (his vulcan is what B is) */
	if (!of) out[n++] = hacks;
	for (int k = 0; of && k < 3 && of[k].name; ++k) out[n++] = of[k];
	return n;
}

static int moves_of(Move out[MOST], const Crossmod *m, int navi) {
	int n = 0;
	if (!m && navi) return navi_moves(out, navi);
	out[n++] = buster;
	const CrossmodStrike *strike = m ? crossmod_strike(m->charged) : NULL;
	out[n] = strike ? (Move){ BTN_B, strike->name, strike->how, crossmod_strike_power(strike, 1), strike->rate, 1 } : charged[m ? m->charged : CROSSMOD_SHOT];
	if (m && m->charged == CROSSMOD_SHOT && m->rate) out[n].power = out[n].each = m->rate;
	++n;
	if (m && m->chips == CROSSMOD_HELD_ROLLING) out[n++] = held_rolling;
	if (m && m->chips == CROSSMOD_HELD_COMBO) out[n++] = held_combo;
	if (m && m->chips != CROSSMOD_HELD_CHIPS && crossmod_shields(m)) out[n++] = held_shield;
	if (m && m->chips == CROSSMOD_HELD_CHIPS) {
		out[n++] = held_burst;
		out[n++] = held_sword;
	}
	static char said[32];
	if (m && n + 2 <= MOST) n += own_moves(out + n, m, said);
	return n;
}

void title_moves_draw(int x, int y, const Crossmod *m, int navi) {
	Move of[MOST];
	const int n = moves_of(of, m, navi);
	SDL_Rect in = look_window(x, y, TITLE_MOVES_W, TITLE_MOVES_H, 0, false);
	const int right = in.x + in.w - 4;
	const SDL_Color none = { 0 };
	look_caps(right - look_caps_width("POWER"), in.y + 3, "POWER", LOOK_DIM, none);
	look_rule(in.x + 4, in.y + HEAD_H, in.w - 8, LOOK_SHADE);
	/* (one column for the buttons, as wide as the widest of them on this pad) */
	const int key = SDL_max(control_key_width(BTN_A), control_key_width(BTN_B)), text = in.x + 4 + key + 4;
	for (int i = 0; i < n; ++i) {
		const int top = in.y + HEAD_H + 3 + i * ROW_H;
		char power[16], more[16];
		snprintf(power, sizeof power, of[i].hits > 1 ? "%dx%d" : "%d", of[i].power, of[i].hits);
		snprintf(more, sizeof more, "+%d ATK", of[i].each);
		control_key(in.x + 4, top + 1, of[i].button, false);
		look_text(text, top, of[i].name, LOOK_TEXT, LOOK_SHADE, TEXT_LEFT);
		look_caps(text, top + 15, of[i].how, LOOK_DIM, none);
		if (!of[i].power) continue;   /* (the chip's own, or the hack's) */
		look_text(right, top, power, LOOK_TEXT, LOOK_SHADE, TEXT_RIGHT);
		if (of[i].each) look_caps(right - look_caps_width(more), top + 15, more, LOOK_GOLD, none);
	}
}

void title_moves_describe(FILE *f, const Crossmod *m, int navi) {
	Move of[MOST];
	const int n = moves_of(of, m, navi);
	fprintf(f, "navimoves ");
	for (int i = 0; i < n; ++i) fprintf(f, "%s%s %dx%d+%d", i ? ", " : "", of[i].name, of[i].power, of[i].hits, of[i].each);
	fprintf(f, "\n");
}
