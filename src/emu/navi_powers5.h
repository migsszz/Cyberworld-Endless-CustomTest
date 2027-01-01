/* BN5's playable Navis as they fight in their own game (docs/rom/bn5-navis-played.md): the charged shot each has as
 * himself and no Soul has, NapalmMan's gatling for a buster, GyroMan's over a hole, ShadowMan's decoy on B and back, the
 * chips four of them charge, his element and his shoes. What an attack throws is BN5's own object, moved in with the BN5
 * Navis who are met as bosses; what he does as he throws it is run from here, a frame at a time. */
#ifndef CW_NAVI_POWERS5_H
#define CW_NAVI_POWERS5_H

#include <stdbool.h>
#include <stdint.h>

enum { NAVI_POWERS5_LAST = 12 };   /* BN5's own numbers of them, ProtoMan 1 to ToadMan 12 */

/* Where his own animations 0x10 to 0x17 are in the body he is given, MegaMan's poses being at those numbers */
#define NAVI_POWERS5_ANIMS 0x30

/* `navi` in every battle from the next on, 0 none; false where BN5's ROM, a Navi's code or a hook is not there */
bool navi_powers5(int navi);
/* Whether they can be, put in at the first call */
bool navi_powers5_there(void);

/* From a hook, r5's object `he`: whether A held charges chip `id` for him, and that he is one */
bool navi_powers5_charges(uint32_t he, int id);
bool navi_powers5_is(uint32_t he);
/* (between frames) whose attacks the battle's player has, 0 none of theirs */
int navi_powers5_now(void);
/* ... whether power attack `id` is the chips' he charges, used as it is let go */
bool navi_powers5_used(uint32_t he, int id);
/* ... and his own written into the battle's NaviStats as he is made (navi_played.c's hook) */
void navi_powers5_made(void);

#endif
