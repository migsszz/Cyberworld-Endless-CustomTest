/* The allies who join a mission met in a run (docs/game/liberation/
 * overview.md, Allies who join): beside the Navis whose Souls or Crosses
 * the run holds, others fill the board's places, whoever the layer's seed
 * picks, more of them the deeper the run is and the harder its threat.
 * The Liberation mode's team is the player's own: none there. */
#ifndef CW_LIBERATION_GUESTS_H
#define CW_LIBERATION_GUESTS_H

#include <stdint.h>

#include "liberation_board.h"

/* The places beside MegaMan of a board of act `act` with room for `own` by
 * BN5's teams, in this run: more past its first cycle and by its threat */
int lib_guest_room(int own);
/* The Navis beside those of `t->held`, in the order they are asked, into
 * `navi`: how many */
int lib_guests(const LibTeam *t, uint8_t navi[LIB_HELD]);

#endif
