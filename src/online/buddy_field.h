/* A buddy in the run's own battles (docs/game/buddies.md): a Navi beside
 * MegaMan on his side of the field, one of BN6's own MegaMen as a party's
 * partner is (party_field.h), in the Navi's body, his NaviStats his own
 * (arena_team_navi.h). He is no enemy turned round: he takes a pad's keys as
 * MegaMan does, and buddy_brain.h holds the pad. */
#ifndef CW_BUDDY_FIELD_H
#define CW_BUDDY_FIELD_H

#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

/* The hooks, once: nobody joins until one is set; `wanted` whether the battle now beginning is his too */
bool buddy_field_install(bool (*wanted)(void));
/* `navi` (MATE_*) beside MegaMan from the next battle on, `hp` of `max` left to him and his buster's Attack, 1 on; 0 nobody */
bool buddy_field_set(int navi, int hp, int max, int attack);
/* his body where BN6 draws him from again, after another had its room (rival_field.h) */
void buddy_field_dress(void);
/* his HP as the last battle left it */
int buddy_field_hp(void);
/* the state's line: `buddy NAVI hp N @COLUMN,ROW` while a battle has him, else `buddy none` */
void buddy_field_describe(FILE *f);

#endif
