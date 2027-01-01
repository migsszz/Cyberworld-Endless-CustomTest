/* lib_body.h */
#include "lib_body.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "bn6_families.h"
#include "bn6_look.h"
#include "custom_cross.h"
#include "custom_hero.h"
#include "debug.h"
#include "emu.h"
#include "guardians.h"
#include "liberation_board.h"
#include "liberation_team.h"
#include "navi_body.h"
#include "navi_field.h"
#include "navi_played.h"
#include "rom.h"
#include "rom_hack.h"
#include "rom_hack_parts.h"
#include "xnavi.h"

#define BN6_NAVIS_FROM 0x2E   /* list 2's first number read through list 0, as guardian_battle_sprite has it */

/* Where BN5's twelve do more in their Soul than MegaMan's sixteen, their own of it (SearchMan's and NapalmMan's guns, TomahawkMan's
 * axe), or a swing or a shot, by their Soul's number */
static const uint8_t past5[][8] = {
	[MATE_PROTOMAN] = { 5 }, [MATE_GYROMAN] = { 0xE }, [MATE_SEARCHMAN] = { 0x10, 0x11 }, [MATE_NAPALMMAN] = { 0x13, 0x13, 0x10, 0x11 },
	[MATE_MAGNETMAN] = { 0xE }, [MATE_TOMAHAWKMAN] = { 0x11 }, [MATE_KNIGHTMAN] = { 5, 0xC }, [MATE_TOADMAN] = { 0xE },
};

int lib_body_played(int navi) {
	const int own = navi == MATE_PROTOMAN ? NAVI_PLAYED_PROTO : lib_mate_cross(navi);
	/* (the hack's look of him has no pictures for his own attacks: its sprites with BN6's Navis) */
	const bool redrawn = rom_hack_with(HACK_SPRITES) && rom_hack_navi_of(rom_hack_with(HACK_SPRITES), own);
	return own && !rom_hack_navi(own) && !redrawn ? own : 0;
}

/* The hacks' Crosses by the Navi they are of, where the list has another in the Navi's place (TaurusFire's is none of SF Black
 * Ace's five): Taurus, Wolf and Corvus. ElecMan and ChargeMan, whom no hack touches, have BN6's own moves in the form of
 * their number. BN5's twelve are no hack's: theirs are their Souls' */
int lib_body_form(int navi) {
	static const uint8_t hack_form[] = { 0, 1, 2, 3, 9, 5 };
	int c = lib_mate_cross(navi);
	if (lib_body_played(navi)) return 0;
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

/* his sprite on the field and his portrait, his game's own of both */
static bool outside(int navi, CrossmodBody *b) {
	const int g = lib_navi_guardian(navi), other = lib_navi_sprite(navi);
	const uint8_t *rom = g ? R.data : XR[XROM_BN5_DS_US].data;
	const uint32_t base = custom_cross_base(BN6_LOOK_FIELD_WORD);
	if (!rom || !base) return false;
	const uint32_t lists = g ? R.layout->sprite_lists : XR[XROM_BN5_DS_US].layout->sprite_lists;
	uint32_t n = 0, mug = 0;
	uint8_t *s = xnavi_sprite_bytes(rom, lists, BN6_SPRITES_FIELD, g ? guardian_sprite(g) : other, &n);
	const bool ok = s && navi_field(s, n, (int)(rom_u32(base + 4) / 4), CROSSMOD_HERO_FIELD, &b->field);
	free(s);
	const int face = g ? guardian_face(g) : other;
	if (face >= 0) b->mug.data = xnavi_sprite_bytes(rom, lists, BN6_SPRITES_FACES, face, &mug);
	b->mug.size = mug;
	return ok;
}

/* a name as long as BN6's lines hold, where its MegaMan's seven letters cut it short */
static const char *called(int navi) {
	static char s[16];
	if (navi == MATE_TOMAHAWKMAN) return "Tomahwk";
	const char *name = lib_navi_name(navi);
	const size_t n = strlen(name), kin = sizeof "Man" - 1;
	snprintf(s, sizeof s, "%.*s", (int)(n > CROSSMOD_CALLED && !strcmp(name + n - kin, "Man") ? n - kin : n), name);
	return s;
}

bool lib_body_dive(int navi) {
	CrossmodBody b = { 0 };
	uint32_t form;
	bool ok = read_of(navi, crossmod_body_at(), &b, &form) && outside(navi, &b);
	b.dives = true;
	b.letters = custom_hero_called(called(navi), b.name);
	ok = ok && custom_hero_dive(&b, form, lib_navi_name(navi));
	printf("character: %s %s (%d, %d and %d bytes)\n", lib_navi_name(navi), ok ? "dives" : "has no body to dive in", (int)b.sprite.size, (int)b.field.size, (int)b.mug.size);
	free(b.field.data);
	free(b.mug.data);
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
