/* The PET at home (second_home.c, issue #79): MegaMan's face with the
 * run's next step in the town, and with the profile's record on the
 * title (second.h's second_title_draw). */
#ifndef CW_SECOND_HOME_H
#define CW_SECOND_HOME_H

#include "gfx.h"

/* The town's panel in the body `b` of the PET's frame (and the PET's
 * menu's and its screens' without one of their own) */
void second_home_draw(SDL_Rect b);
/* The request held (S2.home_job) under its heading from (x, y), `w` wide,
 * down to `bottom`: the y under it */
int second_request(int x, int y, int w, int bottom);
/* Under a layer's map on a display with the room (second_large): the next
 * step and the request held, a line each at the foot of `b`; what is left
 * for the map */
SDL_Rect second_map_foot(SDL_Rect b);
/* MegaMan's face twice as large in its slot from (x, y), SECOND_FACE_W
 * wide (SECOND_FACE_H tall): the PET's screens' */
#define SECOND_FACE_W 86
#define SECOND_FACE_H 102
void second_face(int x, int y);
/* ... another's, BN6's mugshot `face` (a mail's sender) */
void second_mugshot(int face, int x, int y);
/* ... three times as large, on a display with the room (second_large) */
#define SECOND_FACE_LARGE_W 126
#define SECOND_FACE_LARGE_H 150
void second_mugshot_large(int face, int x, int y);
/* ... `scale` times as large about its middle, (x, y), without a slot */
void second_mugshot_at(int face, int x, int y, int scale);

#endif
