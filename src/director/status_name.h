/* The PET's status screen headed for who dives: a hack heads it MEGA MAN
 * where BN6 has STATUS (rom_hack.h), in tiles of its own. Where a character
 * of the player's own dives (diver_name.h) his name stands there, set from
 * the second screen's letters in the heading's colours (docs/rom/pet-and-second-screen.md). */
#ifndef CW_STATUS_NAME_H
#define CW_STATUS_NAME_H

#include <stdbool.h>

/* Each frame, after the game's: the heading, as soon as it is up; `named`
 * where the run's diver is not MegaMan */
void status_name_update(bool named);

#endif
