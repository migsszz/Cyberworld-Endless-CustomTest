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
	int k, i, pose, held;   /* who (crossmod_kit.h's), which of an encounter's moves, and his animations, -1 none */
	bool foe;               /* he fights by himself: no blow past what a Navi's deals, and against MegaMan his panels lit before it */
	int x, y;               /* the panel it is for, an encounter's */
	int power;              /* its damage where the chip has it, 0 his mod's */
} Blow;

/* One frame of it: he, his attack's variables */
void blows_step(const Blow *b, uint32_t he, uint32_t r7);

/* The foe nearest `he`, in columns and then in rows: false none on the field */
bool blows_near(uint32_t he, int *fx, int *fy);

/* BN6's own ice cube as a wave's sprite, made in `out` from the player's ROM: its size, 0 where there is none */
#define BLOWS_ICE 0x500u
uint32_t blows_ice(uint8_t out[BLOWS_ICE]);

/* What a held chip brings with it, in the frame it is used: tornados, a burner */
void blows_beside(const Blow *b, uint32_t he);

/* The waves it sends, which the kit's hooks on BN6's ask about: whether object `o` is one, */
bool blows_sent(uint32_t o);
/* ... come up on a panel, each frame on it, and going to the next (r0 its column, r1 its row; true where it goes no further) */
void blows_in(uint32_t o, const CrossmodStrike *s);
void blows_on(uint32_t o, const CrossmodStrike *s);
bool blows_next(uint32_t o, const CrossmodStrike *s, HookRegs *r);

#endif
