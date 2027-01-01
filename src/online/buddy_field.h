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
/* Who is beside MegaMan from the next battle on, NULL nobody: a Navi of the games' by `navi` (MATE_*), or one of the player's own
 * characters by `own` (custom_hero.h), who has all of his mod's kit and rival_brain.h at his pad. False where he cannot be */
typedef struct {
	int navi;
	uint32_t own;
	int hp, attack;   /* (his buster's, 1 on) */
	int tier;         /* ... and an own one's version: how many kinds of chip he has (rival_moves.h) */
} Buddy;
bool buddy_field_set(const Buddy *b);
/* whether `object` is he, a character of the player's: from a hook */
bool buddy_field_own(uint32_t object);
/* his body where BN6 draws him from again, after another had its room (rival_field.h) */
void buddy_field_dress(void);
/* his HP as the last battle left it */
int buddy_field_hp(void);
/* the state's line: `buddy NAVI hp N @COLUMN,ROW` while a battle has him, else `buddy none` */
void buddy_field_describe(FILE *f);

#endif
