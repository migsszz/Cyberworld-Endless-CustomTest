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
/* (its nine themes at 0x26-0x2E are its story's alone, which no layer plays) */
static const uint16_t black_ace_sounds[] = { 0x58, 0x59, 0x5A, 0x5B, 0x5C, 0x5D, 0x5E, 0x5F, 0x60, 0x61, 0x62, 0x63,
	0xD0, 0xE0, 0x104, 0x117, 0x148, 0x150, 0x159, 0x167, 0x16B, 0x16E, 0x172, 0 };

/* (its new Crosses' chip uses, each a copy of 0x0801C050's) */
static const uint32_t black_ace_splits[] = { 0x08CEF158, 0x08CEF4A4, 0x08CEF7F0, 0x08DDE6FC, 0x08E2E9C4, 0x08E335A0, 0x08E4151C, 0x08E5DEBC, 0 };

/* (what stands where, by the readers of each stretch: docs/rom/rom-hacks.md, In parts) */
static const RomHackSpan black_ace_map[] = {
	{ 0x00D8E0, HACK_MECHANICS }, { 0x00D8EA, HACK_UI }, { 0x02FCD8, HACK_MECHANICS }, { 0x02FD60, HACK_UI },
	{ 0x031CC4, HACK_MECHANICS }, { 0x032A00, HACK_SPRITES }, { 0x0AE000, HACK_MECHANICS }, { 0x0B0600, HACK_SPRITES },
	{ 0x120000, HACK_MECHANICS }, { 0x139000, HACK_UI }, { 0x158000, HACK_MECHANICS }, { 0x159F48, HACK_SPAN_ALWAYS },
	{ 0x15AE18, HACK_SPAN_SONGS }, { 0x1B9000, HACK_MUSIC }, { 0x1C0000, HACK_SOUNDS }, { 0x6A0000, HACK_SPRITES },
	{ 0x6E5D50, HACK_UI }, { 0x7F0000, HACK_MECHANICS },
	{ 0x7F8400, HACK_UI }, { 0x800000, HACK_MECHANICS }, { 0, 0 },
};

/* (SF Black Ace's CROSSSELECT reads each row's form from a table of its
 * own, 0x087FE370; its rows' art spells the names; docs/rom/rom-hacks.md) */
static const RomHack hacks[] = {
	{ "Mega Man Battle Network 6: SF Black Ace (hack of Cybeast Gregar, USA)", "230148e1d24b64a1806b3c0ea7653ae0799280ba",
		"BR5E", 15699960, 3307570, "black-ace", "SF Black Ace", {
			{ "Libra", 6, 0, "Breaker", NULL },
			{ "Corvus", 9, 1, "Aqua", "Fire chips +30" },
			{ "Cancer", 8, 2, "Elec", "Aqua chips +30" },
			{ "Gemini", 10, 3, "Wood", NULL },
			{ "Ophiuca", 7, 4, "Fire", NULL },
		},
		/* (the title's load list, 0x02FCD8, names its picture's; the looks' accent is the visor) */
		0xDE660C, 0xDEA364, 0xDEA8B4,
		{ { 0x001C, 0x0060, 0x2000 }, { 0x001C, 0x0060, 0x2000 }, { 0x0288, 0, 0x4800 }, { 0x4100, 0, 0x2800 } }, black_ace_navis,
		black_ace_chips, black_ace_sounds, black_ace_splits,
		black_ace_map, 0x031CEC, 0x032970, 0x084DC040, 0x0C, "Black Ace" },
	/* (the same build of the hack with its other five forms in the list, its own Beast Out and title) */
	{ "Mega Man Battle Network 6: SF Red Joker (hack of Cybeast Gregar, USA)", "cd55e4d55f043bd53dd460c7d3ad76e9be0f48bc",
		"BR5E", 15699960, 3304263, "red-joker", "SF Red Joker", {
			{ "Cygnus", 4, 0, "Sword", "Null chips +10" },
			{ "Taurus", 1, 1, "Aqua", "Fire chips +50" },
			{ "Virgo", 5, 2, "Elec", NULL },
			{ "Crown", 2, 3, "Wood", "Elec chips +20" },
			{ "Wolf", 3, 4, "Fire", "Sword chips +30" },
		},
		0xDEA994, 0xDEE708, 0xDEEC48,
		{ { 0x001C, 0x0060, 0x2000 }, { 0x001C, 0x0060, 0x2000 }, { 0x0288, 0, 0x4800 }, { 0x4100, 0, 0x2800 } }, black_ace_navis,
		black_ace_chips, black_ace_sounds, black_ace_splits,
		black_ace_map, 0x031CEC, 0x032970, 0x084DC040, 0x0B, "Red Joker" },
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
	const RomHack *hack = rom_hack_with(HACK_MECHANICS);
	if (cross > ROM_HACK_CROSSES) {
		hack = rom_hack_twin(hack);
		cross -= ROM_HACK_CROSSES;
	}
	return hack && cross >= 1 && cross <= ROM_HACK_CROSSES ? &hack->crosses[cross - 1] : NULL;
}

bool rom_cross_there(int cross) { return cross <= ROM_HACK_CROSSES || !rom_hack_with(HACK_MECHANICS) || rom_hack_twin_read_in(); }

const RomHackNavi *rom_hack_navi_of(const RomHack *hack, int navi) {
	const RomHackNavi *n = hack ? hack->navis : NULL;
	while (n && n->navi && n->navi != navi) ++n;
	return n && n->navi ? n : NULL;
}

const RomHackNavi *rom_hack_navi(int navi) { return rom_hack_navi_of(rom_hack_with(HACK_MECHANICS), navi); }

bool rom_hack_chip(int id) {
	const RomHack *hack = rom_hack_with(HACK_MECHANICS);
	const uint16_t *own = hack ? hack->chips : NULL;
	while (own && *own && *own != id) ++own;
	return own && *own;
}

#define CROSSES 10       /* the forms that are Crosses, 1-10 */
#define BEAST 11         /* Beast Out in none */
#define CROSS_BEAST 12   /* ... and each one's Beast Out, this + it (bn6.h's BN6_FORM_CROSS_BEAST) */

int rom_cross_of_form(int form) {
	int base = form > CROSS_BEAST ? CROSS_BEAST : 0, own = form - base;
	const RomHack *hack = rom_hack_with(HACK_MECHANICS);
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

int rom_fire_cross(void) {
	const RomHack *hack = rom_hack_with(HACK_MECHANICS);
	for (int c = 0; hack && c < ROM_HACK_CROSSES; ++c)
		if (hack->crosses[c].element == 1) return c + 1;
	return 1;
}

const char *rom_fire_cross_name(void) {
	const RomHackCross *own = rom_hack_cross(rom_fire_cross());
	return own ? own->name : "HeatCross";
}
