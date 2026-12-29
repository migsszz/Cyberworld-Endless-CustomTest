/* The colours BN6 tells things apart by with nothing else to go on, beside
 * Colour filter's note: the NaviCust's six blocks and the Mystery Data's
 * three. All of them take the filter as the game's own do, so a player sees
 * which one parts them. docs/game/accessibility.md */
#ifndef CW_OPTIONS_COLOURS_H
#define CW_OPTIONS_COLOURS_H

#include <SDL.h>

/* The slot they need, and them in its field */
#define OPTIONS_COLOURS_W 54
void options_colours_draw(SDL_Rect field);

#endif
