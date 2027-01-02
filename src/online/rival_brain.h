/* What one of the player's characters does who fights by himself, against MegaMan (rival_field.h) or beside him
 * (buddy_field.h): the keys he holds, by what stands on the field */
#ifndef CW_RIVAL_BRAIN_H
#define CW_RIVAL_BRAIN_H

#include <stdbool.h>
#include <stdint.h>

#include "crossmod.h"

/* How he fights, by his charged attack: a saber's rushes to the front and keeps at it; a shot's stands off, shoots and
 * changes his row; one over an area's stays at the back, out of MegaMan's row, and lets it go from there */
enum { RIVAL_SABER, RIVAL_GUN, RIVAL_AREA };

typedef struct {
	int side;             /* 1 against MegaMan, 0 beside him */
	int style, tier;      /* ... and his version: 0 plain, 1 EX, 2 SP, each quicker and with two kinds of chip more (rival_moves.h) */
	uint8_t element;      /* his mod's (CrossmodElement), */
	uint32_t who;         /* ... and his number */
	int charge;           /* how long B is held for his charged attack, */
	int reach;            /* ... and how many panels ahead it reaches, 0 all of his row */
	bool slash;           /* ... whether his charged attack is a saber's, two panels deep, which lights them first */
	bool shield, combo;   /* his own of each (crossmod_kit.h) */
	CrossmodHeld held;    /* what a chip held charges for him, */
	CrossmodHolding holds;   /* ... which, where it is his mod's own */
	bool special;         /* his mod's special on B and back, */
	int again;            /* ... and the iterations till he does it again */
	uint8_t moves[CROSSMOD_BOSS];   /* an encounter's own moves, no chip of BN6's (boss_brain.h), */
	int nmoves, idle;     /* ... how many (0 a player's character), and the frames he stands between two */
} RivalWay;

/* ... all of it by his mod's charged attack, `shield` and `combo` whether his own play */
RivalWay rival_way(CrossmodCharged charged, CrossmodHeld held, uint8_t element, uint32_t who, int side, int tier, bool shield, bool combo);

/* ... what else his mod gives him: the chips he charges, and his special (`on_left` which, where it is the mod's own) */
void rival_way_more(RivalWay *way, CrossmodHolding holds, CrossmodSpecial special, CrossmodCharged on_left);

/* ... and an encounter's moves in it: those its tier has, the warp last */
void rival_way_boss(RivalWay *way, const uint8_t moves[CROSSMOD_BOSS], int n, int idle);

/* a battle begun */
void rival_brain_begin(const RivalWay *way);
/* his keys for this iteration of the battle loop, from a hook: `he` his object, `hand` his hand */
uint16_t rival_brain(uint32_t he, uint32_t hand, uint32_t tick);

/* ... whether he is about to swing, his panels lit */
bool rival_brain_aims(void);
/* ... and which kinds of chip he has been dealt in this battle, a bit each: rival_moves.h's six, the one he holds for his mod's
 * own, AreaGrab, the barrier */
int rival_brain_moves(void);

#endif
