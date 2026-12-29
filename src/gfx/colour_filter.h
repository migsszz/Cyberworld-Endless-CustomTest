/* Options' Colour filter (docs/game/accessibility.md, The colour filter):
 * colours moved apart that the game tells things by and that an eye weak in
 * red, green or blue takes for one another. A NaviCust's yellow and green
 * blocks, or green and blue Mystery Data, show nothing but their colour.
 *
 * Each filter carries the difference such an eye does not see into a colour
 * it does see. Greys stay as they are, black to white. It is the last step
 * of what a screen shows: lcd_frame.h's table ends with it, and what takes
 * no table (a screen of the app's own, the second screen) takes it alone. */
#ifndef CW_COLOUR_FILTER_H
#define CW_COLOUR_FILTER_H

#include <stdint.h>

/* The filters, by assist.h's choices of ASSIST_COLOURS: for an eye weak in
 * red, in green and in blue */
typedef enum { COLOUR_FILTER_OFF, COLOUR_FILTER_PROTAN, COLOUR_FILTER_DEUTAN, COLOUR_FILTER_TRITAN, COLOUR_FILTER_COUNT } ColourFilter;

/* A filter at a strength (0 to 100) as one number, 0 for none of it, below
 * COLOUR_FILTER_NUMBERS; and the player's, as Options has it now */
#define COLOUR_FILTER_NUMBERS (101 * COLOUR_FILTER_COUNT)
unsigned colour_filter_number(ColourFilter f, int percent);
unsigned colour_filter_now(void);

/* An ARGB8888 colour (R at bit 16) through a filter's number, its alpha
 * kept, and `n` pixels of them in place */
uint32_t colour_filter_argb(unsigned number, uint32_t c);
void colour_filter_pixels(unsigned number, uint32_t *px, int n);

#endif
