/* The player's characters as foes (docs/game/meta/custom-crosses.md, Met
 * in a run): who of those whose Enemy is on stands in a guardian's place
 * or a tournament's, by the run's seed alone, so a CONTINUE meets the same. */
#ifndef CW_OWN_FOE_H
#define CW_OWN_FOE_H

#include <stdbool.h>
#include <stdint.h>

/* (--dev ownfoe=K: the K-th installed, and in every place one may take; K + 100 * T has them all stand as version T, 1 EX and 2 SP) */
#define OWN_FOE_TIERS 100
extern int own_foe_debug;

/* None of them in a run that is the same for everybody (the week's, a shared dive) */
void own_foe_none(bool shared);
/* One of them for a place of layer `depth` (`salt` tells its places apart), never the one who dives: custom_hero.h's number,
 * 0 none */
uint32_t own_foe_draw(int depth, uint32_t salt);
/* ... and only for one place in `each` */
uint32_t own_foe_once_in(int depth, uint32_t salt, int each);
/* The version a foe stands as, `tier` his place's, unless one is asked for above */
int own_foe_tier(int tier);

#endif
