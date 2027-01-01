/* A custom character's built-in traits in BN6's engine (crossmod_traits.h;
 * a run on Full, run.h's run_full): over MegaMan's stats each time BN6 makes
 * them from the NaviCust's board, so a program adds to them as to any; and
 * on a hit he takes. */
#ifndef CW_NAVI_TRAITS_H
#define CW_NAVI_TRAITS_H

#include "crossmod_traits.h"

/* The traits the run's MegaMan has from now on, NULL none: as its core is set up */
void navi_traits_set(const CrossmodTraits *t);
/* ... and NULL where he has none */
const CrossmodTraits *navi_traits(void);
/* The bugs of the next battle, two good and a bad one by `roll`, for who has TRAIT_BUGS: on his stats as BN6 next makes them */
void navi_traits_bugs(uint32_t roll);
/* What a hit of `dealt` takes of the HP of the object at `object`, MegaMan, `hit` false a loss by no attack (the core's thread) */
uint32_t navi_traits_hurt(uint32_t object, uint32_t dealt, uint32_t hp, bool hit);

#endif
