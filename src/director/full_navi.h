/* A run on Full (run.h's run_full; docs/game/meta/custom-crosses.md, Full):
 * what the custom character's mod has built in, over the run. His stats and
 * the hits he takes are src/emu/navi_traits.h's; here his HP, his DarkChips
 * and the bugs a battle gives him. */
#ifndef CW_FULL_NAVI_H
#define CW_FULL_NAVI_H

#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

/* The run's character's traits on the core, none where the run is not on
 * Full: as its scene begins, after custom_hero_wear */
void full_navi_wear(void);
/* The run begun: his HP for MegaMan's, his DarkChips, his stats made again */
void full_navi_begin(void);
/* Back on the map, `battles` fought on this layer: the next one's bugs */
void full_navi_fought(unsigned battles);
/* Whether a DarkChip used heals him and costs nothing; then done */
bool full_navi_dark(void);
/* A state line, `traits none` or their names */
void full_navi_describe(FILE *f);

#endif
