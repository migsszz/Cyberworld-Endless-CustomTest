/* The player's custom Crosses (docs/game/meta/custom-crosses.md): the Hub OS
 * characters of theirs that are its Crosses on Options' Mods page (cross_choice.h),
 * Crosses past the ten of the games. Put in once, as the core starts, so a
 * change plays from the next start. */
#ifndef CW_CUSTOM_CROSS_H
#define CW_CUSTOM_CROSS_H

#include <stdbool.h>

#include "crossmod.h"
#include "crossmod_install.h"

/* Read and put in, each that is on: after every other install */
void custom_cross_install(void);
/* Their names and strengths known before the core starts (powers.h): the title's setup offers them */
void custom_cross_ready(void);
/* Whether this build has room for any at all */
bool custom_cross_here(void);
/* Whether `file`, on or off, is so only from the next start, and whether
 * it is on and could not be put in at this one */
bool custom_cross_waits(const char *file);
bool custom_cross_failed(const char *file);
/* The player's characters, in the folder chosen and then among the ROMs (crossmod_each) */
bool custom_cross_each(bool (*take)(const char *path, void *user), void *user);
/* ... and their encounters (crossmod_foe_each) */
bool custom_cross_foes(bool (*take)(const char *path, void *user), void *user);

/* (custom_hero.c's too) What sets one apart, in the words of BN6's Crosses; what its charges are to BN6, `sprite` its
 * battle's; and where MegaMan's own sprite is in the ROM's file by the word that names it, 0 nowhere */
const char *custom_cross_strong(const Crossmod *m);
CrossmodPut custom_cross_put(const Crossmod *m, const CrossmodSprite *sprite);
/* ... and what of his is not him, made into `of` (freed by custom_cross_effects_free, the install done) */
typedef struct { CrossmodSprite sparks, thrown, flown, boss[CROSSMOD_BOSS]; } CrossEffects;
void custom_cross_effects(const Crossmod *m, CrossEffects *of, CrossmodPut *put);
void custom_cross_effects_free(CrossEffects *of);
uint32_t custom_cross_base(uint32_t word);

#endif
