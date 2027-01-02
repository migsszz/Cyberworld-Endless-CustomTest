/* The charged attacks that are a mod's own and none of BN6's (crossmod.h's
 * CrossmodCharged from CROSSMOD_TORNADO on): what each is told by in the
 * mod's script, the mod's pictures it plays and its numbers, the script's
 * (docs/game/meta/custom-crosses.md). Played by crossmod_blows.c; nothing
 * of a script is run. */
#ifndef CW_CROSSMOD_STRIKE_H
#define CW_CROSSMOD_STRIKE_H

#include <stdbool.h>
#include <stdint.h>

#include "crossmod.h"

/* How it strikes: something of his that flies down the row, or finds a foe's row as it goes; his sparks on the three panels
 * of the column ahead; his arms down the row; BN6's own flames all down it; his own over the three ahead; a step up to the first foe
 * of the row and a blow that breaks the panel; a ride down the row and back; two columns crossed, one from above and one from below. An encounter's: something that falls on a panel, one
 * that goes round the three by three panels before him, and his way to another panel. A held chip's or B and back's: fire down
 * a foe's whole column; a flame a panel further each time, towards a foe's row; a burst over three by three panels, or `many`
 * on one each; what comes up under every foe and strikes them again; his own panel made holy, for a tenth of his HP */
typedef enum { STRIKE_FLIES, STRIKE_SEEKS, STRIKE_COLUMN, STRIKE_REACHES, STRIKE_FLAMES, STRIKE_JET, STRIKE_STEPS, STRIKE_RIDES,
	STRIKE_SPIKES,
	STRIKE_FALLS, STRIKE_CIRCLES, STRIKE_WARPS,
	STRIKE_BURNS, STRIKE_WALKS, STRIKE_BLASTS, STRIKE_ROOTS, STRIKE_BLESSES } CrossmodAct;

typedef struct {
	const char *name, *how;   /* as the MOVESET page has it, */
	const char *word;         /* ... and what his script has where it is his */
	const char *pose, *held;  /* his states as he does it, and then till its end (NULL none) */
	const char *flies, *stays;   /* what leaves him, and what stands a panel ahead meanwhile */
	uint8_t pictures;         /* as many of the pose's, 0 all */
	uint8_t up;               /* what flies is so many pixels over its panel */
	CrossmodAct act;
	uint8_t element;          /* as BN6 keeps a hit's: 1 Fire to 4 Wood, and its second wheel's bit */
	uint8_t base, rate;       /* its damage, and more an Attack */
	uint8_t charge, less;     /* frames B is held, and fewer a Charge */
	uint8_t at, hold, ends;   /* frames to the blow, to `held`, and to the end */
	uint8_t each;             /* ... and from a panel to the next */
	bool push;                /* who it strikes goes a panel back */
	bool boss;                /* an encounter's, in the mod's pictures of a file of its own ("FILE:STATE"): none of a player's characters' */
	uint8_t many;             /* ... so many of them (0 one), */
	bool line;                /* ... all down a row, one after another */
	bool other;               /* not his charged attack: a held chip's, or B and back's (crossmod_chips.h), */
	uint8_t rows;             /* ... what flies, in so many rows at once, */
	uint8_t where;            /* ... its burst's middle (STRIKE_AHEAD panels ahead, 0 himself, STRIKE_AT_FOE round the nearest foe), */
	uint16_t wait;            /* ... and frames till B and back does it again */
} CrossmodStrike;

#define STRIKE_BREAK 0x10
#define STRIKE_WIND  0x20
#define STRIKE_FRIEND 34     /* who throws it for him is there so long */
#define STRIKE_AHEAD  3
#define STRIKE_AT_FOE 9
#define STRIKE_PANELS 3      /* as far as his arms and his flame reach */

/* The attack's, NULL for one of BN6's */
const CrossmodStrike *crossmod_strike(CrossmodCharged c);
/* An encounter's moves by its script, in `m`'s own order (crossmod.h's CROSSMOD_BOSS): those it draws all of, its warp last; none where it has no attack known here */
void crossmod_strike_boss(Crossmod *m, const char *lua);
/* Which is his by the script `lua` (its comments out), CROSSMOD_SHOT none: the mod draws all it plays */
CrossmodCharged crossmod_strike_of(const Crossmod *m, const char *lua);
/* Its damage at so much Attack */
int crossmod_strike_power(const CrossmodStrike *s, int attack);

#endif
