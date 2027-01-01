/* One of the player's characters in a guardian's arena (docs/game/meta/
 * custom-crosses.md, Met in a run): on one layer in four of those with a
 * plain guardian, by the run's seed. The guardian's HP and data stay his. */
#ifndef CW_BOSS_OWN_H
#define CW_BOSS_OWN_H

#include <stdbool.h>
#include <stdint.h>

#include "guardian_objs.h"

/* Who stands on this layer in the place of guardian `navi`, NULL the guardian himself (guardian_objs.h's guardian_own) */
const GuardianOwn *boss_own(int navi);

#endif
