/* crossfinal.h. */
#include "crossfinal.h"

#include <stdint.h>
#include <stdio.h>

#include "claims.h"
#include "emu.h"
#include "rom.h"
#include "rom_hack_parts.h"

#define BUS 0x08000000u
#define BEAST_REF      0x080293E0u  /* the form Beast Out's commit writes (BN6_BEAST_COMMIT): 0x0B or 0x0C, */
#define BEAST_OVER_REF 0x080293E4u  /* ... and BeastOver's, twelve on */
#define FACES          0x0801E700u  /* the emotion window's face by form */
#define FACE_RED       0x16         /* ... Red Joker's, */
#define FACE_GREY      0x14         /* ... Black Ace's */
#define FORM_RED       0x0B

/* what the two draw apart: Beast Out's button, its card's picture, that picture's palette, the card's letters */
static const struct { uint32_t at, size; } art[] = { { 0x6E5950, 0x400 }, { 0x720F70, 0x540 }, { 0x723750, 0x20 }, { 0x72A8D8, 0x70 } };
#define ARTS (sizeof art / sizeof *art)

static bool other_now;

bool crossfinal_there(void) {
	for (size_t i = 0; i < ARTS; ++i)
		if (!rom_hack_twin_at(art[i].at, art[i].size)) return false;
	return rom_hack_with(HACK_CROSSES) && rom_hack_unified();
}

void crossfinal_set(bool other) {
	if (other == other_now || !emu_ready() || !crossfinal_there()) return;
	const RomHack *own = rom_hack_with(HACK_CROSSES), *hack = other ? rom_hack_twin(own) : own;
	claims_begin("a hack's Beast Out (crossfinal.c)");
	/* (its pictures and faces are the hack's Sprites) */
	bool looks = rom_hack_with(HACK_SPRITES) != NULL;
	for (size_t i = 0; looks && i < ARTS; ++i)
		emu_write_data(BUS + art[i].at, other ? rom_hack_twin_at(art[i].at, art[i].size) : R.data + art[i].at, art[i].size);
	uint8_t face = hack->mark == FORM_RED ? FACE_RED : FACE_GREY, both[2] = { FACE_RED, FACE_GREY }, over[2] = { face, face };
	if (looks) {
		emu_write_data(FACES + FORM_RED, both, sizeof both);
		emu_write_data(FACES + FORM_RED + 12, over, sizeof over);
	}
	emu_write32(BEAST_REF, hack->mark);
	emu_write32(BEAST_OVER_REF, hack->mark + 12u);
	claims_end();
	other_now = other;
	printf("crossfinal: Beast Out is %s's\n", hack->title);
}
