/* NAVI SELECT's second page, by L (title_navi.h): what the one under
 * the cursor does in a battle, a row a move: its button, its name, how it is
 * used and how hard it hits. */
#ifndef CW_TITLE_MOVES_H
#define CW_TITLE_MOVES_H

#include <stdio.h>

#include "crossmod.h"

/* The list, its window's corner at (x, y), TITLE_MOVES_W x TITLE_MOVES_H:
 * of `m`, or NULL the games' own `navi` (liberation_board.h's MATE_*), 0 MegaMan */
#define TITLE_MOVES_W 173
#define TITLE_MOVES_H 134
void title_moves_draw(int x, int y, const Crossmod *m, int navi);
/* What `navi` charges, in a word or two */
const char *title_moves_charged(int navi);
/* ... a state line of it, each move by its name and its damage */
void title_moves_describe(FILE *f, const Crossmod *m, int navi);

#endif
