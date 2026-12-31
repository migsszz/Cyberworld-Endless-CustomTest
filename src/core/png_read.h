/* A PNG read from memory, for the pictures of a player's own mods
 * (crossmod.h): every colour type at 8 bits a channel or fewer, not
 * interlaced, which is what pixel art is saved as. */
#ifndef CW_PNG_READ_H
#define CW_PNG_READ_H

#include <stddef.h>
#include <stdint.h>

#define PNG_READ_MOST 2048   /* a side's pixels at most */

/* The picture, 4 bytes a pixel (red, green, blue, alpha), freed by the
 * caller; NULL where it is no PNG this reads. */
uint8_t *png_read(const uint8_t *data, size_t n, int *w, int *h);

#endif
