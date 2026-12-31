/* Which Beast Out in no Cross a hack of Gregar with two versions gives
 * (docs/rom/rom-hacks.md, Both versions' forms): both forms' bodies and
 * attacks are in either ROM, and a version differs in the form's number,
 * its button and card on the Custom screen and its face. The other
 * version's are taken from its file (rom_hack_parts.h). */
#ifndef CW_CROSSFINAL_H
#define CW_CROSSFINAL_H

#include <stdbool.h>

/* Whether both can be had: a hack with its Crosses, playing as one with its other version */
bool crossfinal_there(void);
/* The one the next Custom screen gives: the hack's own, or its other
 * version's. The engine's, not the core's state: set again as often as
 * wanted, written only as it changes */
void crossfinal_set(bool other);

#endif
