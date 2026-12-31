/* crossfaces.h */
#include "crossfaces.h"

#include <stdio.h>

#include "bn6.h"
#include "bytes.h"
#include "claims.h"
#include "emu.h"
#include "free_space.h"
#include "rom.h"
#include "soul_room.h"
#include "soullook.h"
#include "soulproxy.h"

#define BUS        0x08000000u
#define PAL_SIZE   0x20u
#define FACES_WERE (SOUL_FACE_BN4 + 1)   /* BN6's and the Souls' */
#define FACES_NOW  (FACES_WERE + CROSSFACES * CROSSFACE_MOODS)
#define TILES_AT   FREE_CROSS_FACES
#define TABLE_AT   (TILES_AT + CROSSFACES * CROSSFACE_BYTES)
#define PALS_AT    ((TABLE_AT + 4u * FACES_NOW + 15u) & ~15u)
_Static_assert(PALS_AT + PAL_SIZE * FACES_NOW <= FREE_CROSS_FACES_END, "the grown faces in their room");

/* Gregar's faces of its own five, by mood: plain, worried, in Beast Out */
#define FACE_CROSS   0x05
#define FACE_WORRIED 0x0A
#define FACE_BEAST   0x0F
#define FACE_AFTER   0x14
#define FALZAR_FIRST 6
#define FALZAR_LAST  10

static bool falzars(uint32_t form) {
	if (form > BN6_FORM_CROSS_BEAST) form -= BN6_FORM_CROSS_BEAST;
	else if (form == BN6_FORM_PROXY && soulproxy_armed() && soulproxy_installed()) return false;   /* (a Soul's) */
	return form >= FALZAR_FIRST && form <= FALZAR_LAST;
}

/* (r4 the form, r6 its face, of either of the two readers at its end) */
static HookAct shown(HookRegs *r, void *user) {
	(void)user;
	if (falzars(r->r[4]) && r->r[6] >= FACE_CROSS && r->r[6] < FACE_AFTER) r->r[6] += FACES_WERE - FACE_CROSS;
	return HOOK_CONTINUE;
}
_Static_assert(FACE_WORRIED == FACE_CROSS + CROSSFACES && FACE_BEAST == FACE_WORRIED + CROSSFACES && FACE_AFTER == FACE_BEAST + CROSSFACES,
	"Gregar's faces in the order of the moods");

/* the table by form as Gregar has it: Falzar's five on its own five's faces */
static bool gregars(void) {
	for (uint32_t c = 0; c < CROSSFACES; ++c)
		if (R.data[BN6_FORM_MUGSHOTS - BUS + FALZAR_FIRST + c] != FACE_CROSS + c || R.data[BN6_FORM_MUGSHOTS - BUS + 1 + c] != FACE_CROSS + c) return false;
	return rom_u32(BN6_FACES_REF - BUS) == BN6_FACES && rom_u32(BN6_FACE_PALS_REF - BUS) == BN6_FACE_PALS;
}

bool crossfaces_install(const uint8_t *tiles, const uint8_t *pals) {
	static bool done;
	if (done) return true;
	if (!R.data || !emu_ready() || !gregars()) return false;
	/* (the Souls' copies where they stand, else BN6's own) */
	uint32_t faces = emu_read32(BN6_FACES_REF), colours = emu_read32(BN6_FACE_PALS_REF);
	const uint32_t have = faces == BN6_FACES ? SOUL_FACE_FIRST : FACES_WERE;
	claims_begin(SOULLOOK_CLAIMS);   /* (its tables, grown again) */
	emu_write(TILES_AT, tiles, CROSSFACES * CROSSFACE_BYTES);
	for (uint32_t f = 0; f < FACES_NOW; ++f) {
		uint8_t pal[PAL_SIZE] = { 0 };
		uint32_t at = emu_read32(faces);
		if (f < have) {
			at = emu_read32(faces + 4 * f);
			for (uint32_t b = 0; b < PAL_SIZE; ++b) pal[b] = emu_read8(colours + PAL_SIZE * f + b);
		} else if (f >= FACES_WERE) {
			at = TILES_AT + (f - FACES_WERE) % CROSSFACES * CROSSFACE_BYTES;
			for (uint32_t b = 0; b < PAL_SIZE; ++b) pal[b] = pals[(f - FACES_WERE) * PAL_SIZE + b];
		}
		emu_write32(TABLE_AT + 4 * f, at);
		emu_write(PALS_AT + PAL_SIZE * f, pal, sizeof pal);
	}
	done = emu_hook(BN6_FACE_OF_FORM_OUT, shown, NULL) && emu_hook(BN6_FACE_OF_FORM2_OUT, shown, NULL);
	if (done) {
		emu_write32(BN6_FACES_REF, TABLE_AT);
		emu_write32(BN6_FACE_PALS_REF, PALS_AT);
	}
	claims_end();
	printf("crossfaces: %s\n", done ? "Falzar's five Crosses' own faces in the emotion window" : "a hook NOT placed: Gregar's faces for Falzar's Crosses");
	return done;
}
