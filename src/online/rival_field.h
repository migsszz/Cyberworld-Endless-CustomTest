/* One of the player's own characters against MegaMan (docs/game/tournament.md,
 * Your own characters): a MegaMan of BN6's on side 1 in an enemy's place, as
 * a NetBattle's other player is, in the character's body with his charged
 * attack (crossmod_rival), and rival_brain.h at his pad. */
#ifndef CW_RIVAL_FIELD_H
#define CW_RIVAL_FIELD_H

#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

/* The next battle's first enemy is the character numbered `id` (custom_hero.h)
 * at `hp`, in version `tier` (0 plain, 1 EX, 2 SP: his Attack 1, 3 and 5); false where he cannot be, the
 * battle's own enemy left in it */
bool rival_field_next(uint32_t id, int hp, int tier);
/* whether it is, or is under way */
bool rival_field_on(void);
/* that battle is over, or never came */
void rival_field_over(void);
/* the state's lines while one fights: `rivalnavi NAME hp N @COLUMN,ROW` */
void rival_field_describe(FILE *f);

#endif
