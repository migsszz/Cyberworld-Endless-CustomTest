#include "rom_hack.h"

#include <string.h>

#include "rom.h"
#include "rom_hack_parts.h"

#ifdef CW_BN6_WIDE
/* (its names' table, BN6's at 0x6EED00, spells them in eight letters) */
static const RomHackNavi black_ace_navis[] = {
	{ 1, "TaurusFire", "The Charging Flame", 248, 96, 40, 0, 0, 0 },
	{ 3, "WolfWoods", "Fang of the Forest", 96, 144, 200, 0, 0, 0 },
	{ 4, "JackCorvus", "Wings of Black Fire", 232, 120, 40, 0, 0, 0 },
	{ 6, "ClockMan", "Keeper of the Hours", 80, 200, 120, -20, -46, 0 },
	{ 7, "WodImpt", "The Heavy Hand", 216, 96, 88, -3, -62, 0 },
	{ 8, "Rogue", "The Lone Blade", 168, 120, 232, -20, -46, 0 },
	{ 9, "DreadJoker", "The Iron Terror", 232, 64, 40, -20, -80, 0 },
	{ 10, "LifeVirus", "Heart of the Swarm", 104, 192, 80, -24, -66, 0 },
	{ 11, "RogueNoise", "Echo of the Lone Blade", 96, 144, 232, 0, 0, 0 },
	{ 12, "CygnusWing", "Lord of White Wings", 136, 200, 232, -20, -80, 0 },
	{ 13, "CancerBubble", "Pincers of the Tide", 240, 120, 56, -22, -42, 0 },
	{ 15, "HarpNote", "Voice of the Strings", 240, 112, 152, -18, -50, 0 },
	{ 16, "BugStyle", "The Unfinished Form", 176, 136, 232, -13, -44, 9 },
	{ 0 },
};

/* (its attacks' records in the cartridge's blank ones, 203-207; its chips in the places of BN6's DarkChips, 286-290, and
 * of Falzar's Gigas and of WhiCapsl's art) */
static const uint16_t black_ace_chips[] = { 203, 204, 205, 206, 207, 286, 287, 288, 289, 290, 302, 306, 308, 309, 310, 313, 382, 0 };
static const uint16_t black_ace_attacks[] = { 203, 204, 205, 206, 207, 0 };
/* (its nine themes at 0x26-0x2E are its story's alone, which no layer plays) */
static const uint16_t black_ace_sounds[] = { 0x58, 0x59, 0x5A, 0x5B, 0x5C, 0x5D, 0x5E, 0x5F, 0x60, 0x61, 0x62, 0x63,
	0xD0, 0xE0, 0x104, 0x117, 0x148, 0x150, 0x159, 0x167, 0x16B, 0x16E, 0x172, 0 };

/* (its new Crosses' chip uses, each a copy of 0x0801C050's) */
static const uint32_t black_ace_splits[] = { 0x08CEF158, 0x08CEF4A4, 0x08CEF7F0, 0x08DDE6FC, 0x08E2E9C4, 0x08E335A0, 0x08E4151C, 0x08E5DEBC, 0 };

/* (what stands where, by the readers of each stretch: docs/rom/rom-hacks.md, In parts. Attack code its enemies' and
 * its chips' moves share goes with either, and the few places its Crosses' run through with those too: C6676 to F0D48.
 * 0x20B70 on is what goes by a form; 0x1CD04 and 0x1E6F4 the emotion window's, whose faces are from 0x72AF50 (the Navis'
 * first); 0x1EE06 the HP box's map; 0x4DC040 the sprite of a place with none, a ring BN6 never draws: blank here, as the
 * hack's Crosses draw it) */
#define S (1u << HACK_SPRITES)
#define O (1u << HACK_SOUNDS)
#define M (1u << HACK_MUSIC)
#define U (1u << HACK_UI)
#define E (1u << HACK_ENEMIES)
#define C (1u << HACK_CHIPS)
#define X (1u << HACK_CROSSES)
static const RomHackSpan black_ace_map[] = {
	{ 0x00D8E0, E | C }, { 0x00D8EA, U }, { 0x00EF34, E | C }, { 0x00F060, X }, { 0x00FCBC, E | C }, { 0x00FCD5, X }, { 0x010000, E | C },
	{ 0x0100F6, E }, { 0x0100F8, X }, { 0x0108B8, E }, { 0x0108F4, X }, { 0x0117D8, E }, { 0x012E1A, X }, { 0x014550, E }, { 0x014E80, X },
	{ 0x01545A, E }, { 0x01545C, X }, { 0x015584, E }, { 0x015588, X }, { 0x01CD04, E }, { 0x01CD78, S }, { 0x01E6F4, E }, { 0x01E719, S },
	{ 0x01EE06, E }, { 0x01EE14, U }, { 0x02035A, E }, { 0x0209CC, X }, { 0x020B70, E }, { 0x021DA8, X }, { 0x02408C, C },
	{ 0x024168, E | C | X }, { 0x025F24, C }, { 0x025F50, E | C }, { 0x026268, C }, { 0x02644C, X }, { 0x028ADA, C }, { 0x028AE8, X },
	{ 0x028B6C, C }, { 0x028B70, X }, { 0x0293E0, C }, { 0x0293E8, X }, { 0x029EF6, C }, { 0x029F68, X }, { 0x02A000, C }, { 0x02FCD8, E },
	{ 0x02FD60, U }, { 0x030000, E }, { 0x031CC4, E | C }, { 0x032A00, S }, { 0x0AE000, E | C }, { 0x0B0600, S }, { 0x0BA470, E },
	{ 0x0C6676, E | C }, { 0x0C667C, E | C | X }, { 0x0CBBFC, E | C }, { 0x0CBC00, E | C | X }, { 0x0CCDF0, E | C }, { 0x0CCDF4, E | C | X },
	{ 0x0D98BC, E | C }, { 0x0D98C0, E | C | X }, { 0x0EC098, E | C }, { 0x0EC0A4, E | C | X }, { 0x0ED1BC, E | C }, { 0x0ED1C0, E | C | X },
	{ 0x0ED2E0, E | C }, { 0x0ED2E4, E | C | X }, { 0x0ED32C, E | C }, { 0x0ED334, E | C | X }, { 0x0ED7C0, E | C }, { 0x0ED808, C },
	{ 0x0ED8B8, E | C }, { 0x0ED8BC, E | C | X }, { 0x0ED920, E | C }, { 0x0ED928, E | C | X }, { 0x0ED9D0, E | C }, { 0x0ED9D4, C },
	{ 0x0EDEA8, E | C }, { 0x0EDEAC, E | C | X }, { 0x0EF1E0, E | C }, { 0x0EF1E4, E | C | X }, { 0x0EF768, E | C }, { 0x0EF76C, E | C | X },
	{ 0x0EFBD0, E | C }, { 0x0EFBD4, E | C | X }, { 0x0F067C, E | C }, { 0x0F0680, E | C | X }, { 0x0F06F4, E | C }, { 0x0F06FC, E | C | X },
	{ 0x0F0CF4, E | C }, { 0x0F0CF8, E | C | X }, { 0x0F0D44, E | C }, { 0x0F0D48, E | C | X }, { 0x0F1800, E | C }, { 0x120000, E },
	{ 0x139000, U }, { 0x158000, C }, { 0x159F48, HACK_SPAN_ALWAYS }, { 0x15AE18, HACK_SPAN_SONGS }, { 0x1B9000, M }, { 0x1C0000, O },
	{ 0x4DC040, S }, { 0x4DC738, HACK_SPAN_ALWAYS }, { 0x6A0000, S }, { 0x6E5D50, U }, { 0x6E7510, S }, { 0x6EEB80, C }, { 0x6EF350, E },
	{ 0x6F0900, E | C | X }, { 0x72AF50, C }, { 0x72D330, S }, { 0x734000, C }, { 0x73C000, E | C }, { 0x73D000, C }, { 0x7F0000, E },
	{ 0x7F8400, U }, { 0x7FE370, E }, { 0x7FE380, X }, { 0x800000, E }, { 0, 0 },
};
#undef S
#undef O
#undef M
#undef U
#undef E
#undef C
#undef X
/* (the sprites' lists its Crosses draw from: MegaMan's bodies, a Navi's their attacks call up, the attacks' own) */
static const RomHackRange black_ace_cross_sprites[] = { { 0x031CEC, 0x031D24 }, { 0x031DB4, 0x031DB8 }, { 0x031E00, 0x031FA4 }, { 0, 0 } };
/* (the armour over his body in a Cross, blank in the hack, whose bodies wear their own: the words of the overlays' kinds 1 to 0x12 in lists 3 and 4. 0x31E0C and
 * 0x31F64 the barrel and the shield on his arm, which its bodies have drawn on in part) */
static const RomHackRange black_ace_cross_worn[] = { { 0x031E00, 0x031E04 }, { 0x031E0C, 0x031E14 }, { 0x031E34, 0x031E38 }, { 0x031E44, 0x031E48 },
	{ 0x031E78, 0x031E7C }, { 0x031F44, 0x031F58 }, { 0x031F64, 0x031F68 }, { 0x031F8C, 0x031F90 }, { 0x032008, 0x03200C }, { 0x0320DC, 0x0320E0 }, { 0, 0 } };

/* (TomahawkCross's axe raised and swung, ChargeCross drawn up and off, GroundCross going under. The hack has a shot
 * there, a hurt and lunges it coloured for no Cross: of its finished ones, a stand and the sword's step and swing) */
/* (the cartridge's own ten: 10 to 60 and 10 or 20 an Attack. Each of these stays under what it does in the hack, 100 to 160 whatever the Attack; WolfCross's is the cartridge's SlashCross's already) */
static const RomHackShot black_ace_shots[] = {
	{ 0x15, 30, 20 }, { 0x78, 30, 10 }, { 0x55, 30, 10 }, { 0x25, 30, 10 }, { 0x62, 15, 10 },   /* Libra, Corvus, Cancer, Gemini, Ophiuca (two hits) */
	{ 0x66, 4, 1 }, { 0x6C, 10, 20 }, { 0x91, 30, 20 }, { 0x73, 40, 20 }, { 0, 0, 0 } };         /* Cygnus (twelve), Taurus (his buster counts an Attack more: BN6_FORM_BUSTER_BONUS), Virgo, Crown */
static const RomHackPose black_ace_poses[] = { { 18, 15 }, { 19, 6 }, { 20, 15 }, { 21, 6 }, { 22, 15 }, { 0, 0 } };

/* (SF Black Ace's CROSSSELECT reads each row's form from a table of its
 * own, 0x087FE370; its rows' art spells the names; docs/rom/rom-hacks.md) */
static const RomHack hacks[] = {
	{ "Mega Man Battle Network 6: SF Black Ace (hack of Cybeast Gregar, USA)", "230148e1d24b64a1806b3c0ea7653ae0799280ba",
		"BR5E", 15699960, 3307570, "black-ace", "SF Black Ace", {
			{ "Libra", 6, 0, "Breaker", NULL, 0xB07C38 },
			{ "Corvus", 9, 1, "Aqua", "Fire chips +30", 0x585860 },
			{ "Cancer", 8, 2, "Elec", "Aqua chips +30", 0xE04830 },
			{ "Gemini", 10, 3, "Wood", NULL, 0xF0B010 },
			{ "Ophiuca", 7, 4, "Fire", NULL, 0x3C8868 },
		},
		/* (the title's load list, 0x02FCD8, names its picture's; the looks' accent is the visor) */
		0xDE660C, 0xDEA364, 0xDEA8B4,
		{ { 0x001C, 0x0060, 0x2000 }, { 0x001C, 0x0060, 0x2000 }, { 0x0288, 0, 0x4800 }, { 0x4100, 0, 0x2800 } }, black_ace_navis,
		black_ace_chips, black_ace_attacks, black_ace_sounds, black_ace_splits,
		black_ace_map, 0x031CEC, 0x032970, 0x084DC040, black_ace_cross_sprites, black_ace_cross_worn, black_ace_poses, black_ace_shots, 0x0C, "Black Ace" },
	/* (the same build of the hack with its other five forms in the list, its own Beast Out and title) */
	{ "Mega Man Battle Network 6: SF Red Joker (hack of Cybeast Gregar, USA)", "cd55e4d55f043bd53dd460c7d3ad76e9be0f48bc",
		"BR5E", 15699960, 3304263, "red-joker", "SF Red Joker", {
			{ "Cygnus", 4, 0, "Sword", "Null chips +10", 0x2888B8 },
			{ "Taurus", 1, 1, "Aqua", "Fire chips +50", 0xC02038 },
			{ "Virgo", 5, 2, "Elec", NULL, 0x88B0B0 },
			{ "Crown", 2, 3, "Wood", "Elec chips +20", 0x4C9040 },
			{ "Wolf", 3, 4, "Fire", "Sword chips +30", 0x405C78 },
		},
		0xDEA994, 0xDEE708, 0xDEEC48,
		{ { 0x001C, 0x0060, 0x2000 }, { 0x001C, 0x0060, 0x2000 }, { 0x0288, 0, 0x4800 }, { 0x4100, 0, 0x2800 } }, black_ace_navis,
		black_ace_chips, black_ace_attacks, black_ace_sounds, black_ace_splits,
		black_ace_map, 0x031CEC, 0x032970, 0x084DC040, black_ace_cross_sprites, black_ace_cross_worn, black_ace_poses, black_ace_shots, 0x0B, "Red Joker" },
};

const RomHack *rom_hack_at(int i) { return i >= 0 && i < (int)(sizeof hacks / sizeof *hacks) ? &hacks[i] : NULL; }

const RomHack *rom_hack_of(const char code[4], long size, int mark) {
	const RomHack *like = NULL;
	for (size_t i = 0; i < sizeof hacks / sizeof *hacks; ++i) {
		if (size <= 0 || (size_t)size != hacks[i].size || memcmp(code, hacks[i].code, 4)) continue;
		if (hacks[i].mark == mark) return &hacks[i];
		if (!like) like = &hacks[i];
	}
	return like;
}

const RomHack *rom_hack_twin(const RomHack *hack) {
	for (size_t i = 0; hack && i < sizeof hacks / sizeof *hacks; ++i)
		if (&hacks[i] != hack && hacks[i].size == hack->size) return &hacks[i];
	return NULL;
}
#else
const RomHack *rom_hack_twin(const RomHack *hack) {
	(void)hack;
	return NULL;
}

const RomHack *rom_hack_of(const char code[4], long size, int mark) {
	(void)code;
	(void)size;
	(void)mark;
	return NULL;
}

const RomHack *rom_hack_at(int i) {
	(void)i;
	return NULL;
}
#endif

const RomHackCross *rom_hack_cross(int cross) {
	const RomHack *hack = rom_hack_with(HACK_CROSSES);
	if (cross > ROM_HACK_CROSSES) {
		hack = rom_hack_twin(hack);
		cross -= ROM_HACK_CROSSES;
	}
	return hack && cross >= 1 && cross <= ROM_HACK_CROSSES ? &hack->crosses[cross - 1] : NULL;
}

bool rom_cross_there(int cross) { return cross <= ROM_HACK_CROSSES || !rom_hack_with(HACK_CROSSES) || rom_hack_unified(); }

const RomHackNavi *rom_hack_navi_of(const RomHack *hack, int navi) {
	const RomHackNavi *n = hack ? hack->navis : NULL;
	while (n && n->navi && n->navi != navi) ++n;
	return n && n->navi ? n : NULL;
}

const RomHackNavi *rom_hack_navi(int navi) { return rom_hack_navi_of(rom_hack_with(HACK_ENEMIES), navi); }

bool rom_hack_chip(int id) {
	const RomHack *hack = rom_hack_with_code();
	const uint16_t *own = !hack ? NULL : rom_hack_with(HACK_CHIPS) ? hack->chips : hack->attacks;
	while (own && *own && *own != id) ++own;
	return own && *own;
}

#define CROSSES 10       /* the forms that are Crosses, 1-10 */
#define BEAST 11         /* Beast Out in none */
#define CROSS_BEAST 12   /* ... and each one's Beast Out, this + it (bn6.h's BN6_FORM_CROSS_BEAST) */

int rom_cross_of_form(int form) {
	int base = form > CROSS_BEAST ? CROSS_BEAST : 0, own = form - base;
	const RomHack *hack = rom_hack_with(HACK_CROSSES);
	if (!hack) return form;
	/* (SF Black Ace's Beast Out in no Cross is 12, where the cartridge's is 11: the literal at 0x080293E0 on the cartridge) */
	if (form == CROSS_BEAST) return BEAST;
	if (own < 1 || own > CROSSES) return form;
	for (int c = 1; c <= CROSSES; ++c)
		if (rom_form_of_cross(c) == own) return base + c;
	return form;
}

int rom_form_of_cross(int cross) {
	const RomHackCross *own = rom_hack_cross(cross);
	return own ? own->form : cross;
}

/* Which of `hack`'s own five is `form`, -1 for none */
static int row_of_form(const RomHack *hack, int form) {
	for (int c = 0; hack && c < ROM_HACK_CROSSES; ++c)
		if (hack->crosses[c].form == form) return c;
	return -1;
}

RomCrossLook rom_cross_look(int cross) {
	const RomHack *hack = rom_hack_with(HACK_SPRITES);
	int form = rom_form_of_cross(cross), row = row_of_form(hack, form);
	if (row >= 0) return (RomCrossLook){ LOOK_HACK, row, hack->crosses[row].name, hack->crosses[row].tint };
	hack = rom_hack_twin(hack);
	row = rom_hack_twin_read_in() ? row_of_form(hack, form) : -1;
	if (row >= 0) return (RomCrossLook){ LOOK_TWIN, row, hack->crosses[row].name, hack->crosses[row].tint };
	static const char *const names[CROSSES] = { "HeatCross", "ElecCross", "SlashCross", "EraseCross", "ChargeCross",
		"SpoutCross", "TomahawkCross", "TenguCross", "GroundCross", "DustCross" };
	static const uint32_t tints[CROSSES] = { 0xD87000, 0xE0D838, 0x50883C, 0x9050C8, 0xC03038, 0x2C98D8, 0x60B0B0, 0xB0A068, 0xF09028, 0x2C6858 };
	if (form < 1 || form > CROSSES) return (RomCrossLook){ LOOK_CARTRIDGE, form - 1, NULL, 0 };
	return (RomCrossLook){ LOOK_CARTRIDGE, form - 1, names[form - 1], tints[form - 1] };
}

const char *rom_cross_name(int cross) {
	return cross >= 1 && cross <= CROSSES && (rom_hack_with(HACK_SPRITES) || rom_hack_with(HACK_CROSSES)) ? rom_cross_look(cross).name : NULL;
}

int rom_fire_cross(void) {
	const RomHack *hack = rom_hack_with(HACK_CROSSES);
	for (int c = 0; hack && c < ROM_HACK_CROSSES; ++c)
		if (hack->crosses[c].element == 1) return c + 1;
	return 1;
}

const char *rom_fire_cross_name(void) {
	const char *own = rom_cross_name(rom_fire_cross());
	return own ? own : "HeatCross";
}
