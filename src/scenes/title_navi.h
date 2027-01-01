/* NAVI SELECT, the setup's first screen where the player has characters of
 * their own to dive as (custom_hero.h; docs/game/meta/custom-crosses.md):
 * MegaMan and each of them by his portrait in a grid, beside it the one
 * under the cursor, his name, what he charges and his battle body at it. */
#ifndef CW_TITLE_NAVI_H
#define CW_TITLE_NAVI_H

#include <stdbool.h>
#include <stdio.h>

/* On the one who is chosen: 0 MegaMan, k + 1 custom_hero.h's k-th */
void title_navi_open(int chosen);
void title_navi_close(void);
bool title_navi_shown(void);
/* A frame of its keys, and of the portraits read, one each: who is chosen, or */
enum { NAVI_CHOOSING = -1, NAVI_BACK = -2 };
int title_navi_update(void);
void title_navi_draw(int x0, int y0);
/* ... a line of the state: who is under the cursor and his place of them all */
void title_navi_describe(FILE *f);

#endif
