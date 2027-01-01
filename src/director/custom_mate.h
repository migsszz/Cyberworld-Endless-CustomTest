/* The player's characters as allies of the Liberation mode (docs/game/
 * liberation/mode.md, Your own characters): each by his number
 * (custom_hero.h), which the run keeps, his file's pictures made once for
 * the board and for our screens. */
#ifndef CW_CUSTOM_MATE_H
#define CW_CUSTOM_MATE_H

#include <stdbool.h>
#include <stdint.h>

/* What is known of their files forgotten: a run's scene, as it begins */
void custom_mate_forget(void);
/* Whether his file is there and can stand on a board; his name ("" gone) */
bool custom_mate_there(uint32_t id);
const char *custom_mate_name(uint32_t id);
/* How he fights, in a word or two: his charged attack where his script has
 * one BN6 or an older game knows */
const char *custom_mate_moves(uint32_t id);
/* The command he brings to a board (liberation_board.h's LIB_DO_*), by
 * that attack: what a run keeps of it as he is recruited */
int custom_mate_command(uint32_t id);
/* His body and his portrait put in teammates' place `k` (xnavi_mate): the
 * number of both, -1 where they cannot be */
int custom_mate_body(int k, uint32_t id);
/* His portrait, 40 by 48, still, at (x, y) */
void custom_mate_face(uint32_t id, int x, int y);

#endif
