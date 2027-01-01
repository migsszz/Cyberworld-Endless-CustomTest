/* MegaMan in a form for a whole battle (docs/game/liberation/mode.md, Their own
 * bodies): an ally of a liberation fights with a Cross's or a Soul's powers,
 * which BN6 gives by its crossing at the first Custom screen's OK and takes
 * back with a hit of their weakness. Here the form stays, and it can come
 * with nothing seen or heard. */
#ifndef CW_FORM_KEPT_H
#define CW_FORM_KEPT_H

#include <stdbool.h>

/* The battle's: `kept` no weakness breaks MegaMan's Cross; `quiet` his form
 * comes in a few frames, no darkness, summon, white or sound. Both false as
 * BN6 has it. The hooks are placed the first time. */
void form_kept(bool kept, bool quiet);

#endif
