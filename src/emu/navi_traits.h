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

/* An ally's who fights a liberation's battle in MegaMan's place, NULL none: over the stats the battle about to begin takes (BN6
 * makes MegaMan's afresh after it), and what a hit takes of him. His HP is the board's */
void navi_traits_ally_set(const CrossmodTraits *t);
const CrossmodTraits *navi_traits_ally(void);
uint32_t navi_traits_ally_hurt(uint32_t object, uint32_t dealt, bool hit);

/* A foe's, who stands where a link player does (rival_field.h), NULL none: what his side's stats at `stats` have of them as a
 * battle begins (a shield of BN6's where he has none of his own), and what a hit takes */
void navi_traits_foe_set(const CrossmodTraits *t);
const CrossmodTraits *navi_traits_foe(void);
void navi_traits_foe_stats(uint32_t stats);
uint32_t navi_traits_foe_hurt(uint32_t object, uint32_t dealt, bool hit);

#endif
