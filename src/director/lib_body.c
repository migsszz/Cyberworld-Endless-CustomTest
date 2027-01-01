/* lib_body.h */
#include "lib_body.h"

#include <stdio.h>
#include <string.h>

#include "custom_cross.h"
#include "custom_hero.h"
#include "debug.h"
#include "emu.h"
#include "guardians.h"
#include "liberation_board.h"
#include "liberation_team.h"
#include "navi_body.h"
#include "rom.h"
#include "rom_hack.h"
#include "rom_hack_parts.h"

#define BN6_NAVIS_FROM 0x2E   /* list 2's first number read through list 0, as guardian_battle_sprite has it */

/* Where BN5's twelve do more in their Soul than MegaMan's sixteen, their own of it (SearchMan's and NapalmMan's guns, TomahawkMan's
 * axe), or a swing or a shot, by their Soul's number */
static const uint8_t past5[][8] = {
	[MATE_PROTOMAN] = { 5 }, [MATE_GYROMAN] = { 0xE }, [MATE_SEARCHMAN] = { 0x10, 0x11 }, [MATE_NAPALMMAN] = { 0x13, 0x13, 0x10, 0x11 },
	[MATE_MAGNETMAN] = { 0xE }, [MATE_TOMAHAWKMAN] = { 0x11 }, [MATE_KNIGHTMAN] = { 5, 0xC }, [MATE_TOADMAN] = { 0xE },
};

/* The hacks' Crosses by the Navi they are of, where the list has another in the Navi's place (TaurusFire's is none of SF Black
 * Ace's five): Taurus, Wolf and Corvus. ElecMan and ChargeMan, whom no hack touches, have BN6's own moves in the form of
 * their number. BN5's twelve are no hack's: theirs are their Souls' */
int lib_body_form(int navi) {
	static const uint8_t hack_form[] = { 0, 1, 2, 3, 9, 5 };
	int c = lib_mate_cross(navi);
	return rom_hack_with(HACK_CROSSES) ? hack_form[c] : c;
}

/* Him read into `b`, his sprite to go to `at`, and BN6's form his powers are, 0 a Soul */
static bool read_of(int navi, uint32_t at, CrossmodBody *b, uint32_t *form) {
	int c = lib_mate_cross(navi);
	*form = 0;
	if (c) {
		const RomHackNavi *hack = rom_hack_navi(c);
		NaviLook look = { hack ? guardian_battle_sprite(c) - BN6_NAVIS_FROM : c, c, { 0 } };
		/* (ChargeMan rams as he is: BN6 draws his train over a MegaMan left out) */
		if (!hack && navi == MATE_CHARGEMAN) look.past[5] = look.past[6] = look.past[7] = 0x10;
		*form = (uint32_t)lib_body_form(navi);
		static const CrossmodMoves elec = { { 0xFF, 0x0D, 0x00, 0x0B, 0xFF, 0x0D }, 3, 0 }, charge = { { 0xFF, 0x29, 0x00, 0x27, 0xFF, 0xFF }, 1, 0 };
		bool read = look.sprite > 0 && navi_body_read_to(false, &look, at, b);
		if (rom_hack_with(HACK_CROSSES)) b->moves = navi == MATE_ELECMAN ? &elec : navi == MATE_CHARGEMAN ? &charge : NULL;
		return read;
	}
	if (navi < MATE_PROTOMAN || navi > MATE_TOADMAN) return false;
	NaviLook look = { navi, navi, { 0 } };
	memcpy(look.past, past5[navi], sizeof look.past);
	return navi_body_read_to(true, &look, at, b);
}

static bool worn;   /* (the battle's MegaMan is his teammate in his own body) */

bool lib_body_wear(int navi) {
	CrossmodBody b = { 0 };
	uint32_t form;
	bool ok = read_of(navi, crossmod_body_at(), &b, &form) && custom_hero_body(&b, form);
	if (emu_debug_on()) fprintf(stderr, "liberation: %s %s (%d bytes)\n", lib_navi_name(navi), ok ? "fights in his own body" : "has no body to fight in", (int)b.sprite.size);
	navi_body_free(&b);
	return ok;
}

bool lib_body_mate(int navi, CrossmodBody *b) {
	uint32_t form;
	return read_of(navi, crossmod_mate_at(), b, &form);
}

bool lib_body_there(int navi) {
	return navi >= MATE_PROTOMAN && navi <= MATE_TOADMAN && XR[XROM_BN5_DS_US].data && custom_cross_here();
}

void lib_body_worn_is(bool own) { worn = own; }

bool lib_body_worn(void) { return worn; }
