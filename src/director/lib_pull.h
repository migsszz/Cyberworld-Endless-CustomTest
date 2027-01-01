/* The Liberation mode's pull (docs/game/liberation/mode.md, The pull): a
 * screen over Lan's HP, opened by its keeper at the capsule. Zenny or
 * BugFrags for one of three: an ally not met yet, a chip or a NaviCust
 * program, its chances shown, its next ally for sure counted down. The
 * game is held under it, as under the courier's Request BBS. Its picture
 * in lib_pull_draw.c. */
#ifndef CW_LIB_PULL_H
#define CW_LIB_PULL_H

#include <stdbool.h>
#include <stdint.h>

#include "lib_mode.h"

enum { PULL_ASK, PULL_TURN, PULL_GOT };   /* the screen's course: what to pay with, the capsule at work, what came */
#define PULL_TURN_FRAMES 70

typedef struct {
	bool shown;
	int step, t, turn;
	int pay;                  /* the row under the cursor, PULL_ZENNY or PULL_BUGFRAGS */
	int have[PULL_PAYS], cost[PULL_PAYS], free;
	int left, allies;         /* allies still to find, and all there are */
	int kind, id, code;       /* what came: an ally's number, a chip's id and code, a program's variant */
	bool seated;              /* ... the ally into the team, not onto the bench */
	uint32_t was, hush;
} LibPullView;
extern LibPullView PV;

void lib_pull_open(void);
/* The n-th face its capsule turns through, every ally's round and round, 40 by 48 */
void lib_pull_face(int n, int x, int y);
/* (the screen's wiring: director.h, beside the Request BBS's) */

#endif
