/* The logo of a hack's title picture (src/core/rom_hack.h) for the title
 * screen: lifted off the picture's starfield, its number out. */
#ifndef CW_TITLE_HACK_H
#define CW_TITLE_HACK_H

#include <stdbool.h>
#include <stdint.h>

/* `logo`, the whole picture's palette indexes, left holding its logo alone
 * (0 elsewhere), in its place on the title */
void title_hack_logo(uint8_t logo[160][256]);
/* Whether the colour `v` of its palette is one of its dark outlines */
bool title_hack_dark(uint8_t v);

#endif
