/* The emotion window's faces of Falzar's five Crosses. Gregar's table of
 * faces by form (BN6_FORM_MUGSHOTS) gives them its own five's (SpoutCross
 * HeatCross's, TomahawkCross ElecCross's and so on), as its ROM holds none
 * of theirs. Theirs are made as the core starts (src/layer/cross_faces.c)
 * and shown here in the places of those; docs/rom/souls.md. */
#ifndef CW_CROSSFACES_H
#define CW_CROSSFACES_H

#include <stdbool.h>
#include <stdint.h>

#define CROSSFACES 5            /* Falzar's five, forms 6-10 */
#define CROSSFACE_BYTES 0x100   /* a face's tiles, 4 x 2 */
#define CROSSFACE_MOODS 3       /* its palettes: his own, worried, Beast Out */

/* The faces' tiles (CROSSFACES of CROSSFACE_BYTES) and their palettes (the
 * five of a mood after the other's, 16 colours each) put past BN6's and
 * the Souls', and shown by the form. False, nothing changed, where the
 * ROM's faces are not Gregar's (a hack's has its own). After soullook.c. */
bool crossfaces_install(const uint8_t *tiles, const uint8_t *pals);

#endif
