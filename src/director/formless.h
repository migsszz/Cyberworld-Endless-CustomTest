/* A run that takes no form (run.h's run_formless,
 * docs/game/meta/forms.md): what ProtoMan's
 * netbattle pays him where MegaMan gets a power, a NaviCust program. (A
 * guardian's programs are in his Guardian Data: guardian_objs.c.) */
#ifndef CW_FORMLESS_H
#define CW_FORMLESS_H

#include <stddef.h>
#include <stdio.h>

/* The netbattle won: a program of a tier the run has reached that fits
 * beside those on the board, by the layer's seed, and MegaMan's words for
 * it added to `words` (n bytes, '|' apart); nothing where none fits */
void formless_rival_pay(char *words, size_t n);
/* ... given as the words are said, the map its own again */
void formless_give(void);
/* (a headless run's state: how many of that program he has) */
void formless_describe(FILE *f);

#endif
