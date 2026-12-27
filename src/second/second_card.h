/* Cards the second screen's panels share (second_card.c): a chip's, a
 * face's and a NaviCust program's shape. */
#ifndef CW_SECOND_CARD_H
#define CW_SECOND_CARD_H

#include <stdint.h>

#include "gfx.h"
#include "navicust.h"
#include "second_text.h"

/* The code of a chip (a folder's entry), 0 for one that has none, a capsule */
char second_code(uint16_t e);
/* A chip as a card: its picture twice as large, its name, code, element
 * and power beside it, its text under them; `e` chip | code << 9 */
#define SECOND_CARD_H (48 * 2 + 4)
void second_chip_card(uint16_t e, int x, int y, int w);
/* ... the Library's: chip `chip` with the codes it comes in (its record's),
 * or for 0 a number never seen, BN6's "??" and a blank card */
void second_library_card(int chip, int x, int y, int w);
/* On a display with the room (second_large), a chip's picture three times as
 * large from (x, y) in a frame of its rank's colour, SECOND_LARGE_W wide,
 * and beside it, to x + w, its name, `codes` ("" none) and element, `power`
 * as the caller writes it, and its text: the y under them, the same for
 * every chip */
#define SECOND_LARGE_W (56 * 3 + 4)
#define SECOND_LARGE_H (48 * 3 + 4)
int second_chip_card_large(int chip, const char *codes, const char *power, int x, int y, int w);
/* ... the Library's, as second_library_card */
int second_library_card_large(int chip, int x, int y, int w);
/* ... `face` (a mugshot, FACE_NONE an empty frame) in the picture's place,
 * `name` and `lines` in the chip's */
int second_face_card_large(int face, const char *name, const char *lines, int x, int y, int w);
/* The colour a chip of `rank` (second_art.h) is framed in, as BN5 DS frames
 * its chips' pictures */
SDL_Color second_rank_colour(int rank);
/* Rows two to a line from (x, y), `w` wide: the y under them */
int second_rows_two(const SecondRow *r, int n, int x, int y, int w);
/* The Library's pages, a row each across `w` with how much of it is filled
 * under its count, and in a `run` the chips new in it: the y under them */
int second_library_bars(int x, int y, int w, bool run);
/* The programs on MegaMan's board (S2.nc_board), each by its colour, under
 * a heading, three to a line or as many more as keep them above `bottom`:
 * the y under them */
int second_board_list(int x, int y, int w, int bottom);
/* A program's shape on its own 7 x 7 grid in its colour, from (x, y),
 * SECOND_SHAPE_W square */
#define SECOND_SHAPE_CELL 8
#define SECOND_SHAPE_W (7 * SECOND_SHAPE_CELL + 4)
void second_program_shape(const NaviShape *s, int x, int y);
/* ... twice as large, SECOND_SHAPE_LARGE_W square */
#define SECOND_SHAPE_LARGE_W (2 * SECOND_SHAPE_W)
void second_program_shape_large(const NaviShape *s, int x, int y);
/* ... a colour's swatch, `size` square, from (x, y) */
void second_color_swatch(int color, int x, int y, int size);

#endif
