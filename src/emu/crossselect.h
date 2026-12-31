/* CROSSSELECT offering Falzar's five Crosses beside Gregar's (issue #706;
 * docs/rom/souls.md, CROSSSELECT). Gregar's list reads Gregar's five by
 * flags BN6_FLAG_HEAT_CROSS on and commits Cross i as form i + 1, the
 * same code as Falzar's but for its flags; made to read ten (Falzar's
 * flags BN6_FLAG_SPOUT_CROSS on), it commits Falzar's as forms 6-10, the
 * forms Gregar keeps whole in every table by form. Five rows at most, as
 * either game lists. Gregar has no art of Falzar's rows: theirs are made
 * from the ROM's own (src/layer/cross_rows.c) and read from the free
 * space in Gregar's art's place. Under a hack of Gregar with its other
 * version beside it, that version's five stand where Falzar's do
 * (docs/rom/rom-hacks.md, Both versions' forms). */
#ifndef CW_CROSSSELECT_H
#define CW_CROSSSELECT_H

#include <stdbool.h>
#include <stdint.h>

#include "bn6.h"

#define CROSSSELECT_CLAIMS "CROSSSELECT's ten Crosses (crossselect.c)"
#define CROSSSELECT_FALZAR (BN6_CROSSES - BN6_CROSS_ROWS) /* Falzar's five, Crosses 5-9 */
#define CROSSSELECT_ART_BYTES (2u * CROSSSELECT_FALZAR * BN6_CROSS_ART_SIZE) /* their rows' art, the five, then the five grey */
#define CROSSSELECT_PAL_BYTES (2u * CROSSSELECT_FALZAR * 0x20u)            /* their palettes, the five, then the five chosen */

/* CROSSSELECT made to list Falzar's five with their rows' `art` and
 * `pals` (laid out as Gregar's: CROSSSELECT_ART_BYTES and
 * CROSSSELECT_PAL_BYTES), its hooks set; false, nothing written, where
 * the ROM's code is not Gregar's as expected or no art is given (Falzar's
 * then never listed). */
bool crossselect_install(const uint8_t *art, const uint8_t *pals);
/* The first five's rows drawn from `art` and `pals` (kept by the caller, laid
 * out as those above) in place of the ROM's: a hack's looks on another's moves */
void crossselect_first(const uint8_t *art, const uint8_t *pals);
/* Whether it lists Falzar's five (installed in this core) */
bool crossselect_falzar(void);
/* The Crosses it lists, bit i Cross i (0-9, its order: Gregar's five,
 * then Falzar's), of those MegaMan holds: the five the forms screen marks
 * (src/forms/; docs/game/meta/forms-screen.md), the rest held left off its list
 * and its count. All of them until it is set; kept by the engine, not the
 * core, so the director sets it again after a state is loaded. */
void crossselect_active(uint16_t crosses);
/* Cross i's row as CROSSSELECT draws it (9 x 2 tiles, CROSSSELECT_ROW_BYTES;
 * docs/rom/souls.md, CROSSSELECT): its art, in colour as the cursor's row
 * or `grey` as the others, and its palette, the cursor's or `chosen` once
 * its row is taken; Gregar's five from the ROM, Falzar's as made for the
 * core (cross_rows.h); NULL where it has none */
#define CROSSSELECT_ROW_BYTES BN6_CROSS_ART_SIZE
/* The player's custom Crosses (crossmod_install.h), past the ten, from
 * CROSSSELECT_CUSTOM on: the k-th's row, in the same layout (kept by the
 * caller: its art, then its grey; its palette, then its chosen one), which
 * the two below give for its number. BN6 lists it in the place of one of
 * the ROM's own that is not among the five listed, its row and its flag's
 * there; all out again, once the caller has put back what was at the
 * addresses. R says nothing on one */
#define CROSSSELECT_CUSTOM BN6_CROSSES
#define CROSSSELECT_CUSTOMS 5
#define CROSSSELECT_CUSTOM_FLAG 0x1471   /* held while one stands in a place: docs/engine/emulation/layer.md */
void crossselect_custom(int k, const uint8_t *art, const uint8_t *pals);
void crossselect_custom_in(int cross, int k);
void crossselect_customs_out(void);
int crossselect_custom_at(int cross);                /* ... the one in Cross `cross`'s place, -1 none */
uint32_t crossselect_row_at(int cross, bool grey);   /* ... the art's address in the core, 0 where it has none, */
uint32_t crossselect_pal_at(int cross, bool chosen); /* ... the palette's */
uint32_t crossselect_flag_at(int cross);             /* ... and its flag's number's, a word */
const uint8_t *crossselect_row_art(int cross, bool grey);
const uint8_t *crossselect_row_pal(int cross, bool chosen);

#endif
