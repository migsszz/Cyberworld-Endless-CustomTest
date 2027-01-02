/* What an encounter does (crossmod.h's crossmod_foe_read) who fights by
 * himself, in place of rival_brain.h's chips: as its own game has him, he
 * warps about his side, standing a moment after each, a star called down
 * now and then, then warps to the other's row and attacks, each of his
 * version's moves in turn. */
#ifndef CW_BOSS_BRAIN_H
#define CW_BOSS_BRAIN_H

#include <stdint.h>

#include "rival_brain.h"

void boss_brain_begin(const RivalWay *way);
/* his keys for this iteration, `he` his object: B alone, held till the kit has the move and let go */
uint16_t boss_brain(uint32_t he, uint32_t tick);
/* which of his moves he has done in this battle, a bit each by their places */
int boss_brain_moves(void);

#endif
