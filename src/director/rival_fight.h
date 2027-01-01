/* A battle against one of the player's characters (rival_field.h), as a
 * guardian's, a tournament's or a liberation's is forced: he takes the
 * place of a Navi of BN6's on the field. */
#ifndef CW_RIVAL_FIGHT_H
#define CW_RIVAL_FIGHT_H

#include <stdbool.h>
#include <stdint.h>

#include "encounter.h"

/* The version he comes in, as Navi `navi` does at his `version`: 0 plain, 1 EX (BN4's and BN5's V2 and V3), 2 SP; and how it
 * is written after his name ("", " EX", " SP") */
int rival_tier(int navi, int version);
const char *rival_tier_mark(int tier);
/* Character `id` is the next battle's foe at `hp` in version `tier`: its encounter into `e`; false where he cannot be, and nothing changed */
bool rival_fight_next(uint32_t id, int hp, int tier, Encounter *e);
/* ... and over, or where there was none */
void rival_fight_over(void);

#endif
