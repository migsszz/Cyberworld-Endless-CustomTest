/* Cartridge jack-in pictures, valid only from the throw to the landing.
 * See docs/world/home/jack-in.md. */
#ifndef CW_JACK_IN_NATIVE_H
#define CW_JACK_IN_NATIVE_H
#include "display.h"
#include <stdint.h>

enum { JACK_FRAMES = 161 };   /* BN6_JACK_IN_FRAME */
typedef struct JackFilm JackFilm;
JackFilm *jack_film_read(JackStyle style);
void jack_film_draw(const JackFilm *film, int frame, uint32_t *picture);
#endif
