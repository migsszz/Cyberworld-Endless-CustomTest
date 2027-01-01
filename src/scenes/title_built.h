/* NAVI SELECT's third page, by R (title_navi.h), and the PET's: what the
 * one under the cursor has built in, a row each, which a run on Form: Full
 * gives him (crossmod_traits.h; docs/game/meta/custom-crosses.md, Full). */
#ifndef CW_TITLE_BUILT_H
#define CW_TITLE_BUILT_H

#include <stdio.h>

#include "crossmod_traits.h"

/* The list, its window's corner at (x, y), as large as title_moves.h's: of
 * `t`, NULL nothing; `here` in a run, whose own Form it says */
void title_built_draw(int x, int y, const CrossmodTraits *t, bool here);
/* ... a state line of it */
void title_built_describe(FILE *f, const CrossmodTraits *t);

#endif
