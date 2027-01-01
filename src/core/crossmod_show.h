/* A mod's character drawn for a screen of ours (crossmod.h): who dives
 * chosen (title_navi.h), before the core has him. */
#ifndef CW_CROSSMOD_SHOW_H
#define CW_CROSSMOD_SHOW_H

#include <stdbool.h>
#include <stdint.h>

#include "crossmod.h"

/* Where it goes: `w` x `h` pixels, 0xAARRGGBB, `stride` a row; what is clear in a picture leaves them as they are */
typedef struct { uint32_t *px; int w, h, stride; } CrossmodShow;

/* Battle picture `f`, its feet on (x, y), with his cape and his buster where it has them */
void crossmod_show(const Crossmod *m, const CrossmodFrame *f, int x, int y, const CrossmodShow *out);
/* His portrait (a CROSSMOD_TALK), still, in the middle; false where it has none */
bool crossmod_show_face(const Crossmod *talk, const CrossmodShow *out);

#endif
