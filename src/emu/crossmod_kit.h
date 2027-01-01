/* A custom Cross's or character's own moves past MegaMan's (crossmod_install.c,
 * which has the tables and who is who): his gun for the buster, his saber's
 * slashes for a sword chip held, his shield on B and Left, thrown by B
 * again, and his own sparks as he charges. Each from the mod's own pictures
 * (CROSSMOD_MOVE_*), in BN6's hits, guard and objects; its rules are
 * docs/game/meta/custom-crosses.md's, what it stands on
 * docs/rom/custom-crosses.md's (His own moves). */
#ifndef CW_CROSSMOD_KIT_H
#define CW_CROSSMOD_KIT_H

#include <stdbool.h>
#include <stdint.h>

#include "crossmod.h"
#include "hook.h"

typedef struct {
	CrossmodMove moves[CROSSMOD_MOVES];
	int slash;                /* his charged slash's animation, -1 none: the combo's last */
	uint32_t sparks, thrown;  /* where the sprites of his charge and of his shield in the air are, 0 none */
} CrossmodKit;

#define KIT_SIZE 0x10u
/* Its code at `at` and its hooks, once: false where BN6's own is not as
 * expected or a hook finds no place. `rules` the one an object fights as by
 * its side's form, `looks` the one it is drawn as, -1 none */
bool kit_install(uint32_t at, int (*rules)(uint32_t object), int (*looks)(uint32_t object));
/* The `k`-th's (NULL: he is gone) */
void kit_known(int k, const CrossmodKit *kit);
/* Whether he has a shield, and a combo, that play */
bool kit_shields(int k);
bool kit_combo(int k);
/* The sprite BN6 is about to load (BN6_SPRITE_WORD) where it is one of these, 0 BN6's own */
uint32_t kit_sprite_of(const HookRegs *r);
/* (r7 the attack a held chip of his sets up, r0 its family: a sword's his combo) */
void kit_combo_set(HookRegs *r);

#endif
