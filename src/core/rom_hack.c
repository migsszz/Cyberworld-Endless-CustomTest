#include "rom_hack.h"

#include <string.h>

#include "rom.h"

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
		{ { 0x001C, 0x0060, 0x2000 }, { 0x001C, 0x0060, 0x2000 }, { 0x0288, 0, 0x4800 }, { 0x4100, 0, 0x2800 } }, black_ace_navis },
};

const RomHack *rom_hack_at(int i) { return i >= 0 && i < (int)(sizeof hacks / sizeof *hacks) ? &hacks[i] : NULL; }

const RomHack *rom_hack_of(const char code[4], long size) {
	for (size_t i = 0; i < sizeof hacks / sizeof *hacks; ++i)
		if (size > 0 && (size_t)size == hacks[i].size && !memcmp(code, hacks[i].code, 4)) return &hacks[i];
	return NULL;
}
#else
const RomHack *rom_hack_of(const char code[4], long size) {
	(void)code;
	(void)size;
	return NULL;
}

const RomHack *rom_hack_at(int i) {
	(void)i;
	return NULL;
}
#endif

const RomHackCross *rom_hack_cross(int cross) {
	return R.layout && R.layout->hack && cross >= 1 && cross <= ROM_HACK_CROSSES ? &R.layout->hack->crosses[cross - 1] : NULL;
}

const RomHackNavi *rom_hack_navi(int navi) {
	const RomHackNavi *n = R.layout && R.layout->hack ? R.layout->hack->navis : NULL;
	while (n && n->navi && n->navi != navi) ++n;
	return n && n->navi ? n : NULL;
}

#define CROSSES 10       /* the forms that are Crosses, 1-10 */
#define BEAST 11         /* Beast Out in none */
#define CROSS_BEAST 12   /* ... and each one's Beast Out, this + it (bn6.h's BN6_FORM_CROSS_BEAST) */

int rom_cross_of_form(int form) {
	int base = form > CROSS_BEAST ? CROSS_BEAST : 0, own = form - base;
	if (!R.layout || !R.layout->hack) return form;
	/* (SF Black Ace's Beast Out in no Cross is 12, where the cartridge's is 11: the literal at 0x080293E0 on the cartridge) */
	if (form == CROSS_BEAST) return BEAST;
	if (own < 1 || own > CROSSES) return form;
	for (int c = 1; c <= ROM_HACK_CROSSES; ++c)
		if (rom_hack_cross(c)->form == own) return base + c;
	/* (a form none of its Crosses is: no Cross by the number it has) */
	return base ? BEAST : 0;
}

int rom_form_of_cross(int cross) {
	const RomHackCross *own = rom_hack_cross(cross);
	return own ? own->form : cross;
}

int rom_fire_cross(void) {
	for (int c = 1; rom_hack_cross(c); ++c)
		if (rom_hack_cross(c)->element == 1) return c;
	return 1;
}

const char *rom_fire_cross_name(void) {
	const RomHackCross *own = rom_hack_cross(rom_fire_cross());
	return own ? own->name : "HeatCross";
}
