/* formless.h */
#include "formless.h"

#include <stdio.h>
#include <string.h>

#include "bn6.h"
#include "data.h"
#include "emu.h"
#include "forms.h"
#include "game.h"
#include "gamecall.h"
#include "navicust.h"
#include "run.h"

static int owed, given;   /* the program's variant, 0 none; how many of it MegaMan has after it */

static int variant_of(NaviProgram p) {
	for (int v = p.program * 4, kind, color; v < p.program * 4 + 4; ++v)
		if (navicust_part(v, &kind, &color) && color == p.color) return v;
	return 0;
}

void formless_rival_pay(char *words, size_t n) {
	int have = 0, w, h;
	while (have < (int)sizeof run.programs && run.programs[have]) ++have;
	navicust_board((run.depth >= 6) + (run.depth >= 12), &w, &h);
	uint32_t was = rng_state();
	rng_seed(run.layer_seed ^ 0x52495641u);
	NaviProgram p = navicust_find(run.depth, run.programs, have, w, h);
	rng_restore(was);
	owed = p.program ? variant_of(p) : 0;
	if (!owed) return;
	char name[24];
	program_name(p.program, name, sizeof name);
	size_t k = strlen(words);
	if (k < n) snprintf(words + k, n - k, "%s%s", k ? "|" : "", forms_program_words(name));
}

void formless_give(void) {
	if (!owed) return;
	uint32_t item = BN6_PROGRAM_ITEMS + (uint32_t)owed, items = emu_read32(BN6_TOOLKIT + BN6_TOOLKIT_KEY_ITEMS);
	game_call(BN6_GIVE_ITEM | 1u, item, 1);
	given = emu_read8(items + item);
	owed = 0;
}

void formless_describe(FILE *f) {
	if (run_formless()) fprintf(f, "duelprogram %d\n", given);
}
