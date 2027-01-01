/* The player's custom Crosses in BN6's battles (docs/game/meta/custom-crosses.md): the
 * mod's MegaMan in the core's copy past the free space. BN6 keeps no
 * eleventh Cross and lists five at most, so he stands on the form of one
 * of the ROM's own that is not among them, his in every table BN6 reads by
 * the form for as long as he is listed, the ROM's put back after. The
 * tables and the code that reads them are the same in Gregar and in its
 * hacks, so it goes in the same whichever plays; what each has in them is
 * read from the core. The Arena and a shared dive's battle have none of
 * it: their cores are made from the record (xinstall_log.h) and from the
 * run's copy with crossmod_strip over it. */
#ifndef CW_CROSSMOD_INSTALL_H
#define CW_CROSSMOD_INSTALL_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "crossmod.h"

#define CROSSMOD_CLAIMS "a custom Cross (crossmod_install.c)"

typedef struct {
	CrossmodKind kind;
	CrossmodCharged charged;
	uint8_t rate;               /* his charged shot's damage an Attack, 0 as it is */
	bool chips, armed;          /* a held chip charges; his pictures have an arm of his own to shoot with */
	const CrossmodSprite *sprite;
	const uint8_t *face;        /* the emotion window's face, 0x100 bytes, and its palette, 0x20 (NULL: MegaMan's) */
	const uint8_t *face_pal;
	const uint8_t *row, *row_pal;   /* CROSSSELECT's row, as crossselect_custom takes it (kept by the caller) */
} CrossmodPut;

/* The most the next sprite may take (0: no room for one in this build) */
size_t crossmod_room(void);
/* The k-th (of CROSSSELECT_CUSTOMS) put in, once, after every other install;
 * false where the ROM's code is not as expected or a hook found no place
 * (nothing of it then plays) */
bool crossmod_install(int k, const CrossmodPut *put);
/* The Crosses CROSSSELECT is to list (bit i Cross i, CROSSSELECT_CUSTOM
 * on theirs): each of them given a place, the ones they had given back */
void crossmod_listed(uint16_t five);
/* `rom`, a copy of the core's, `size` bytes, as if it had never been put in */
void crossmod_strip(uint8_t *rom, size_t size);

#endif
