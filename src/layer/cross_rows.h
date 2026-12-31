/* CROSSSELECT's rows for Falzar's five Crosses, which Gregar has no art
 * of (src/emu/crossselect.h; docs/game/fidelity.md). */
#ifndef CW_CROSS_ROWS_H
#define CW_CROSS_ROWS_H

#include <stdbool.h>
#include <stdint.h>

/* Falzar's five rows made from the player's ROM, laid out as Gregar's
 * (CROSSSELECT_ART_BYTES of `art`: the five, then the five grey;
 * CROSSSELECT_PAL_BYTES of `pals`: the five, then the five chosen): each
 * Gregar's SlashCross row, its frame, band and text box, with the Navi's
 * face from his battle sprite (his portrait's window, portrait.c) in the
 * left and the Cross's name in the engine's own letters. False where the
 * ROM is not as expected. */
bool cross_rows_make(uint8_t *art, uint8_t *pals);
/* As the core starts: the rows made and CROSSSELECT made to list Falzar's
 * five with them (crossselect_install); nothing where they cannot be made */
void cross_rows_install(void);
/* A row on the third Cross's own as the ROM has it, for the custom Cross (custom_cross.h): its face
 * CROSS_FACE_W x CROSS_FACE_H pixels, a byte each in `pal`'s colours, and
 * its name in five capitals at most; the art and its grey, the palette and
 * its chosen one, as crossselect_custom takes them */
#define CROSS_FACE_W 30
#define CROSS_FACE_H 16
bool cross_row_custom(const uint8_t *face, const uint16_t pal[16], const char *called, uint8_t *art, uint8_t *pals);

#endif
