/* What else a mod's character has past his charged attack (crossmod_moves.c):
 * the chips of one element he charges by holding A, and his special on B
 * and back, each told by his script's words and played by BN6's own
 * (crossmod_kit.c; docs/game/meta/custom-crosses.md). Nothing of a script is run. */
#ifndef CW_CROSSMOD_CHIPS_H
#define CW_CROSSMOD_CHIPS_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "crossmod.h"

/* What a held chip becomes: used itself (`uses`), `times` tenths as strong, he a step up to the foe with it, and with `strike`
 * beside it; or that strike in its place, or BN6's chip `chip`, of `base` and `rate` an Attack */
typedef struct {
	const char *name;
	const char *word, *also;   /* as his charged_card_func has it, and his script */
	uint8_t element, time;     /* the chips' where he does not say, and the frames A is held */
	uint8_t times;
	bool uses, steps;
	CrossmodCharged strike;
	uint8_t chip, base, rate;
} CrossmodHold;

/* His, NULL none (`row` of his CrossmodHolding) */
const CrossmodHold *crossmod_hold(int row);
/* ... by his script `text` (its comments out), what he charges a chip by (`asks`, calculate_card_charge_time_func's) and what
 * he does then (`does`, charged_card_func's): false none known here, or one the mod has not the pictures of */
bool crossmod_holds(Crossmod *m, const char *text, const char *asks, const char *does);
/* ... and as a page has it: "HOLD SWORD CHIP" */
void crossmod_hold_how(const CrossmodHolding *h, char *out, size_t n);
/* What his holding does to who reads it in a line */
const char *crossmod_hold_name(const CrossmodHolding *h);

/* His special by his script: `m->special`, and what it does in `m->boss` */
void crossmod_special(Crossmod *m, const char *text);
/* ... its name, and its damage at no Attack and for each (0 and 0 none) */
const char *crossmod_special_name(CrossmodSpecial s, CrossmodCharged own);
void crossmod_special_power(CrossmodSpecial s, CrossmodCharged own, int *base, int *rate);

#endif
