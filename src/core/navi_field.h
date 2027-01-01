/* A Navi's sprite on the net's field as MegaMan's (docs/rom/custom-crosses.md,
 * A Navi of the games'): every one the games let be played has his first
 * NAVI_FIELD_SAME animations under MegaMan's numbers, and none of those of
 * his story's scenes past them. */
#ifndef CW_NAVI_FIELD_H
#define CW_NAVI_FIELD_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "crossmod.h"

#define NAVI_FIELD_SAME 51
/* `s`, `n` bytes as BN6 keeps a sprite, with `anims` animations, MegaMan's: those it has not are his fighting stance or he
 * stands. Into `out`, its data the caller's to free; false where it is none or past `most` bytes */
bool navi_field(const uint8_t *s, size_t n, int anims, size_t most, CrossmodSprite *out);

#endif
