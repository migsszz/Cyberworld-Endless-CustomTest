/* DarkChips on the run (director_dark.c), for the director's other parts. */
#ifndef CW_DIRECTOR_DARK_H
#define CW_DIRECTOR_DARK_H

#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

void dark_flame_setup(void);
void dark_flame_watch(void);
void dark_price(bool bn6);
void dark_after_battle(void);
/* `n` of the DarkChips BN6's battles play, by `seed`, the run's from its start (full_navi.h) */
void dark_bring(int n, uint32_t seed);
void dark_pack(void);
void dark_forget(void);
void dark_describe(FILE *f);

#endif
