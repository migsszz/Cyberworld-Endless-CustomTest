/* Falzar's five Crosses' faces for the emotion window, made from the
 * player's ROM (src/emu/crossfaces.h shows them; docs/rom/souls.md) */
#ifndef CW_CROSS_FACES_H
#define CW_CROSS_FACES_H

#include <stdbool.h>
#include <stdint.h>

/* The five's tiles and palettes, laid out as crossfaces_install takes them */
bool cross_faces_make(uint8_t *tiles, uint8_t *pals);
/* As the core starts, after the Souls' install: made and shown */
void cross_faces_install(void);

#endif
