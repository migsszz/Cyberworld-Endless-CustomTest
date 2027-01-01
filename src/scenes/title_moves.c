/* title_moves.h. Numbers: a hit's damage at the Attack a run begins with, 1,
 * and what each Attack past it adds, times the blows where they are always as
 * many (the wheel's three as it passes through); each the routine's own that strikes it
 * (crossmod_install.c, crossmod_attacks.c; docs/game/meta/custom-crosses.md). */
#include "title_moves.h"

#include <SDL.h>

#include "buttons.h"
#include "controls_prompt.h"
#include "gfx.h"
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
static const Move held_combo = { BTN_A, "Saber combo", "HOLD SWORD, x4", 160, 60, 1 };
static const Move held_shield = { BTN_B, "Shield", "+ BACK, THEN B", 20, 10, 1 };
static const Move held_sword = { BTN_A, "Double slash", "HOLD SWORD CHIP", 65, 15, 2 };

static int moves_of(Move out[MOST], const Crossmod *m) {
	int n = 0;
	out[n++] = buster;
	out[n] = charged[m ? m->charged : CROSSMOD_SHOT];
	if (m && m->charged == CROSSMOD_SHOT && m->rate) out[n].power = out[n].each = m->rate;
	++n;
	if (m && m->chips == CROSSMOD_HELD_ROLLING) out[n++] = held_rolling;
	if (m && m->chips == CROSSMOD_HELD_COMBO) out[n++] = held_combo;
	if (m && m->chips != CROSSMOD_HELD_CHIPS && crossmod_shields(m)) out[n++] = held_shield;
	if (m && m->chips == CROSSMOD_HELD_CHIPS) {
		out[n++] = held_burst;
		out[n++] = held_sword;
	}
	return n;
}

void title_moves_draw(int x, int y, const Crossmod *m) {
	Move of[MOST];
	const int n = moves_of(of, m);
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
		look_text(right, top, power, LOOK_TEXT, LOOK_SHADE, TEXT_RIGHT);
		look_caps(text, top + 15, of[i].how, LOOK_DIM, none);
		look_caps(right - look_caps_width(more), top + 15, more, LOOK_GOLD, none);
	}
}

void title_moves_describe(FILE *f, const Crossmod *m) {
	Move of[MOST];
	const int n = moves_of(of, m);
	fprintf(f, "navimoves ");
	for (int i = 0; i < n; ++i) fprintf(f, "%s%s %dx%d+%d", i ? ", " : "", of[i].name, of[i].power, of[i].hits, of[i].each);
	fprintf(f, "\n");
}
