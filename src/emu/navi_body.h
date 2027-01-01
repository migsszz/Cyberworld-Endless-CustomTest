/* A Navi's own battle body where BN6 draws MegaMan (docs/game/liberation/mode.md,
 * Their own bodies). Every Navi BN5 lends its liberations and BN6's own five
 * have MegaMan's sixteen first battle animations at MegaMan's numbers, the
 * same poses; what he has past them (0x10 to 0x17, BN5's Souls' charges) is
 * made up of the Navi's own. Both games let them be played, so both have their
 * emotion windows too. */
#ifndef CW_NAVI_BODY_H
#define CW_NAVI_BODY_H

#include <stdbool.h>
#include <stdint.h>

#include "crossmod_install.h"

typedef struct {
	int sprite, navi;         /* his number in list 2, and among his game's playable Navis (his emotion windows'), from 1 */
	uint8_t past[8];          /* his animations for 0x10 on, 0 MegaMan's place for it among the sixteen */
} NaviLook;
/* Him from BN5's ROM (`bn5`) or BN6's; false where it is not read or is not as expected. His bytes are his own till navi_body_free. */
bool navi_body_read(bool bn5, const NaviLook *look, CrossmodBody *out);
/* ... his sprite to go to `at` in the cartridge, not where crossmod_body has it */
bool navi_body_read_to(bool bn5, const NaviLook *look, uint32_t at, CrossmodBody *out);
void navi_body_free(CrossmodBody *b);

#endif
