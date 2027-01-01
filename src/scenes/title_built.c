/* title_built.h */
#include "title_built.h"

#include <SDL.h>

#include "gfx.h"
#include "pet_look.h"
#include "run.h"
#include "title_moves.h"

#define HEAD_H 10
#define ROW_H 13
#define TIGHT 11   /* ... past nine of them */
#define SHOWN 10   /* (the most any of the mods tried has) */

void title_built_draw(int x, int y, const CrossmodTraits *t, bool here) {
	const SDL_Rect in = look_window(x, y, TITLE_MOVES_W, TITLE_MOVES_H, 0, false);
	const SDL_Color none = { 0 };
	if (!t) {
		look_text(in.x + 5, in.y + 6, "No programs", LOOK_DIM, LOOK_SHADE, TEXT_LEFT);
		return;
	}
	const bool on = here && run_full();
	look_caps(in.x + 5, in.y + 3, on ? "ON IN THIS RUN" : here ? "OFF IN THIS RUN" : "WITH FORM: FULL", on ? LOOK_GOLD : LOOK_DIM, none);
	look_rule(in.x + 4, in.y + HEAD_H, in.w - 8, LOOK_SHADE);
	TraitRow rows[TRAIT_ROWS];
	const int n = crossmod_traits_rows(t, rows, TRAIT_ROWS);
	const int step = n > SHOWN - 1 ? TIGHT : ROW_H;
	for (int i = 0; i < n && i < SHOWN; ++i) {
		const int top = in.y + HEAD_H + 2 + i * step;
		look_text(in.x + 5, top, rows[i].name, LOOK_TEXT, LOOK_SHADE, TEXT_LEFT);
		look_caps(in.x + in.w - 4 - look_caps_width(rows[i].how), top + 4, rows[i].how, LOOK_DIM, none);
	}
}

void title_built_describe(FILE *f, const CrossmodTraits *t) {
	char say[320];
	fprintf(f, "navibuilt %s\n", t ? crossmod_traits_say(say, sizeof say, t) : "none");
}
