/* A mod's own charged attack (crossmod_strike.h) as BN6 plays it: a step of
 * crossmod_kit.c's attack family, whose calls it makes. Every panel it
 * reaches is struck by a sword's hit of BN6's, unseen; what flies is BN6's
 * ground wave, in the mod's picture (docs/rom/custom-crosses.md, His own
 * charged attack). */
#ifndef CW_CROSSMOD_BLOWS_H
#define CW_CROSSMOD_BLOWS_H

#include <stdbool.h>
#include <stdint.h>

#include "crossmod_kit.h"
#include "crossmod_strike.h"

typedef struct {
	const CrossmodStrike *s;
	int k, pose, held;      /* who (crossmod_kit.h's), and his animations, `held` -1 none */
	bool foe;               /* he fights by himself: no blow past what a Navi's deals, and against MegaMan his panels lit before it */
} Blow;

/* One frame of it: he, his attack's variables */
void blows_step(const Blow *b, uint32_t he, uint32_t r7);

/* The waves it sends, which the kit's hooks on BN6's ask about: whether object `o` is one, */
bool blows_sent(uint32_t o);
/* ... come up on a panel, each frame on it, and going to the next (r0 its column, r1 its row; true where it goes no further) */
void blows_in(uint32_t o, const CrossmodStrike *s);
void blows_on(uint32_t o, const CrossmodStrike *s);
bool blows_next(uint32_t o, const CrossmodStrike *s, HookRegs *r);

#endif
