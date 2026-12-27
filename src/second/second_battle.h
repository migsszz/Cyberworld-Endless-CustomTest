/* The battle's panel (second_battle.c, issue #74): the chip under the
 * Custom screen's cursor as a card, the chips picked, MegaMan's hand and
 * the enemies while he fights. */
#ifndef CW_SECOND_BATTLE_H
#define CW_SECOND_BATTLE_H

#include "gfx.h"

/* In the body `b` of the PET's frame */
void second_battle_draw(SDL_Rect b);
/* Beside BN6's own chip window, in the column `b` (second_chips.c): the
 * text of what its cursor is on, the chips picked, MegaMan's state and what
 * he knows of a guardian, as far down as they fit */
void second_battle_side(SDL_Rect b);
/* The enemies by name with their HP, `across` to a line, at the foot of
 * `b`: the y they start at */
int second_battle_foes(SDL_Rect b, int across);

#endif
