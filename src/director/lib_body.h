/* An ally of a liberation's team as himself in his battle (docs/game/liberation/mode.md,
 * Their own bodies): MegaMan's Cross or Soul does what it does, and the Navi
 * who lends it is the one seen, in his game's own battle sprite. */
#ifndef CW_LIB_BODY_H
#define CW_LIB_BODY_H

#include <stdbool.h>

#include "crossmod_install.h"

/* He in MegaMan's place for the battle about to begin, till custom_hero_wear; false where his sprite cannot be, MegaMan in his form as it is */
bool lib_body_wear(int navi);

/* ... or read to stand beside him (crossmod_mate); the caller's till navi_body_free */
bool lib_body_mate(int navi, CrossmodBody *b);

/* BN6's form he fights in (a hack's are its Navis' own, whatever its list's order), 0 for BN5's twelve, whose powers are their Souls' */
int lib_body_form(int navi);

/* Whether BN5's Navi `navi` can fight in his body alone, where no Soul of his is in: BN5's ROM read, and the build has room for one */
bool lib_body_there(int navi);

/* Whether the teammate in battle is in his own body, until it is over (custom_hero_wear has the run's own in again):
 * the state's line `matebody` */
void lib_body_worn_is(bool own);
bool lib_body_worn(void);

#endif
