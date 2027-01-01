/* What a character who fights MegaMan does (rival_field.h): the keys he holds, by what stands on the field */
#ifndef CW_RIVAL_BRAIN_H
#define CW_RIVAL_BRAIN_H

#include <stdbool.h>
#include <stdint.h>

#include "crossmod.h"

/* How he fights, by his charged attack: a saber's rushes to the front and keeps at it; a shot's stands off, shoots and
 * changes his row; one over an area's stays at the back, out of MegaMan's row, and lets it go from there */
enum { RIVAL_SABER, RIVAL_GUN, RIVAL_AREA };

typedef struct {
	int style, tier;      /* ... and his version: 0 plain, 1 EX, 2 SP, each quicker and with the next chips up */
	bool slash;           /* ... whether his charged attack is a saber's, two panels deep, which lights them first */
	bool shield, combo;   /* his own of each (crossmod_kit.h) */
	CrossmodHeld held;    /* what a chip held charges for him */
} RivalWay;

/* a battle begun */
void rival_brain_begin(const RivalWay *way);
/* his keys for this iteration of the battle loop, from a hook: `he` his object, `hand` his hand */
uint16_t rival_brain(uint32_t he, uint32_t hand, uint32_t tick);

/* ... whether he is about to swing, his panels lit */
bool rival_brain_aims(void);
/* ... and which kinds of chip he has been dealt in this battle, a bit each: his own, his second, AreaGrab, the barrier */
int rival_brain_moves(void);

#endif
