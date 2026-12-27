/* The folders' panel (second_folder.c, issue #75): the folder as pictures,
 * as BN5 DS's editor shows it on its second screen, and its makeup. */
#ifndef CW_SECOND_FOLDER_H
#define CW_SECOND_FOLDER_H

#include "gfx.h"

/* In the body `b` of the PET's frame */
void second_folder_draw(SDL_Rect b);

/* What the folder is made of in three lines from (x, y) to `right`: its
 * codes (`code`, 0-26, lit; -1 none), its elements, its Megas and Gigas
 * against the limits; the y under them */
int second_folder_makeup(int x, int y, int right, int code);

#endif
