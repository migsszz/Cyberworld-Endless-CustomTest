/* The chips one of the player's characters has when he fights by himself
 * (rival_brain.h), by his mod's element and how he fights: two kinds from
 * his plain version on, two more as EX and two more as SP, and how far
 * each reaches (docs/game/meta/custom-crosses.md, A version up, two moves
 * more). */
#ifndef CW_RIVAL_MOVES_H
#define CW_RIVAL_MOVES_H

#include <stdbool.h>
#include <stdint.h>

#define RIVAL_EACH 2                 /* kinds a version adds, */
#define RIVAL_KINDS (3 * RIVAL_EACH) /* ... and all of them */

/* What a chip reaches: all of his row; all before him, whatever the row; so many panels ahead at most; that far and no nearer */
typedef enum { REACH_ROW, REACH_ANY, REACH_NEAR, REACH_AT } RivalReach;
enum { BESIDE_NONE, BESIDE_FIRST, BESIDE_LAST };
typedef struct {
	uint8_t chip;
	RivalReach reach;
	uint8_t far;             /* REACH_NEAR's and REACH_AT's panels */
	uint8_t beside;          /* ... and the rows beside it at the first of them, or at the last, */
	uint8_t power;           /* its damage at the least, as often as it strikes: more for a version up, none past the chip's own */
} RivalMove;

/* His `kind`-th (of RIVAL_KINDS), `who` telling those with no element apart: NULL past them */
const RivalMove *rival_move(uint8_t element, bool saber, uint32_t who, int kind);

#endif
