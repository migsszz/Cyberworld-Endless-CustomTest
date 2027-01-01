/* The Liberation mode's base (docs/game/liberation/mode.md, The base): Lan's HP between two
 * missions. Its keepers, the pull's at the lab's capsule and the two shops
 * in the ring, their stock the visit's; the pay a mission brings home; the
 * next board, made again as MegaMan leaves for it where his team changed;
 * and MegaMan's words there. */
#ifndef CW_LIB_HUB_H
#define CW_LIB_HUB_H

#include <stdbool.h>

/* A board won and its exit taken: counted and paid, the next mission's
 * depth */
int lib_hub_mission_won(void);
/* The board ahead for the team and allies as they stand, built again only
 * where they changed; false where it could not be */
bool lib_hub_board(void);
/* A visit begins (`fresh`, else a CONTINUE's): its stock, its keepers'
 * words; the shops set again once a CONTINUE's state is back; each frame */
void lib_hub_visit(bool fresh);
void lib_hub_shops(void);
void lib_hub_frame(void);
/* MegaMan's: coming in, and at the pink pad */
const char *lib_hub_arrival_words(void);
const char *lib_hub_pad_words(void);

#endif
