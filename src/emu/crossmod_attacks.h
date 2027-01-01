/* The charged attacks of a custom Cross or character (crossmod_install.c)
 * that BN6 has in parts alone, put together from them: power attacks of
 * ours as Thumb code, and Medicine's poison (docs/rom/custom-crosses.md,
 * His charges). */
#ifndef CW_CROSSMOD_ATTACKS_H
#define CW_CROSSMOD_ATTACKS_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "hook.h"

/* DiVE's for a chip held, each of these its routine as it is at `at`, into
 * `out`; CHIPS_POP is its last instruction, where the hook goes that has the
 * sword swung again. And BN4's Bubbler charged */
#define CHIPS_SIZE 0x60u
#define CHIPS_POP 0x4Cu
void chips_code(uint8_t out[CHIPS_SIZE], uint32_t at);
#define BUBBLE_SIZE 0x40u
void bubble_code(uint8_t out[BUBBLE_SIZE], uint32_t at);
/* A Null chip held: the chip used, and Hell's Rolling at 17 and 3 an
 * Attack a blow, as its wheel strikes some three times in passing and the
 * mod's once, at 50 and 10. The routine as it is at `at`, into `out` */
#define ROLL_SIZE 0x40u
void roll_code(uint8_t out[ROLL_SIZE], uint32_t at);
/* The ground wave BN6's wave chips send, 8 an Attack, and poison in whom
 * it strikes: 42 frames a Speed, a point each 7 */
#define WAVE_SIZE 0x60u
void wave_code(uint8_t out[WAVE_SIZE], uint32_t at);

/* Its hooks, once; and its sprite, BN6's wave in poison's colours, at
 * `at`. False where BN6's own is not as expected */
#define WAVE_SPRITE_SIZE 0x10E8u
bool wave_install(uint32_t at);
/* Where the sprite is that BN6 is about to load (BN6_SPRITE_WORD) where
 * it is for such a wave, 0 BN6's own */
uint32_t wave_sprite_of(const HookRegs *r);

#endif
