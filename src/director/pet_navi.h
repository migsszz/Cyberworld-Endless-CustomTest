/* The PET's STATUS screen's two pages of ours on who dives: L his moves, R
 * what he has built in (title_navi.h draws them), the game held under them. */
#ifndef CW_PET_NAVI_H
#define CW_PET_NAVI_H

#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

bool pet_navi_shown(void);
/* Its frame: true while it holds the game */
bool pet_navi_holds(void);
/* The game's keys: L and R on STATUS open it */
uint32_t pet_navi_keys(uint32_t keys);
void pet_navi_draw(void);
void pet_navi_shut(void);
void pet_navi_describe(FILE *f);

#endif
