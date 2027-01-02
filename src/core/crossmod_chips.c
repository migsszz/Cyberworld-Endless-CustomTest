/* crossmod_chips.h. The numbers are the mods' own scripts', but for what
 * docs/game/meta/custom-crosses.md says is not. */
#include "crossmod_chips.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "crossmod_strike.h"

#define COUNT(a) (int)(sizeof (a) / sizeof *(a))
#define FLASHBOM 57   /* BN6's FlshBom1 */
enum { FIRE, AQUA, ELEC, WOOD, SWORD = 5, WIND = 8, BREAK, NONE };   /* BN6_CHIP_ELEMENT's */

/* (the first his words name) */
static const CrossmodHold holds[] = {
	{ .name = "Two tornados", .word = "create_tornado(", .element = WIND, .time = 45, .times = 10, .uses = true, .strike = CROSSMOD_TORNADOS },
	{ .name = "Burner", .word = "heat_chaser(", .element = FIRE, .time = 60, .times = 10, .uses = true, .strike = CROSSMOD_BURNERS },
	{ .name = "Flash bomb", .word = "FlashBomb", .element = ELEC, .time = 60, .times = 10, .chip = FLASHBOM, .base = 20, .rate = 20 },
	{ .name = "Fire tower", .word = "create_chip_charge_action(", .also = "TOWER", .element = FIRE, .time = 98, .strike = CROSSMOD_TOWER },
	{ .name = "Ice cube", .word = "make_cube(", .element = AQUA, .time = 100, .strike = CROSSMOD_CUBE },
	{ .name = "Big bomb", .word = "bomb_attack(", .element = NONE, .time = 30, .strike = CROSSMOD_BOMB },
	{ .name = "Holy panel", .word = "TileState.Holy", .element = NONE, .time = 100, .strike = CROSSMOD_HOLY },
	{ .name = "Chip, stepping up", .word = "wrap_action(", .element = SWORD, .time = 20, .times = 10, .uses = true, .steps = true },
	{ .name = "Chip x1.5", .word = "Action.from_card(", .also = "increase_card_multiplier(0.5)", .element = BREAK, .time = 90, .times = 15, .uses = true },
	{ .name = "Chip x2", .word = "Action.from_card(", .also = "increase_card_multiplier(1)", .element = WOOD, .time = 90, .times = 20, .uses = true },
};

static const struct { const char *word; uint8_t is; } elements[] = {
	{ "Element.Fire", FIRE }, { "Element.Aqua", AQUA }, { "Element.Elec", ELEC }, { "Element.Wood", WOOD }, { "Element.Sword", SWORD },
	{ "Element.Wind", WIND }, { "Element.Break", BREAK }, { "Element.None", NONE },
};

const CrossmodHold *crossmod_hold(int row) { return row > 0 && row <= COUNT(holds) ? &holds[row - 1] : NULL; }

/* whether the mod draws all a strike of his plays (his pose can be MegaMan's, as he stands) */
static bool draws(const Crossmod *m, CrossmodCharged c) {
	const CrossmodStrike *s = crossmod_strike(c);
	return !s || !s->flies || crossmod_thing(m, s->flies);
}

/* the first element in `text`, -1 none */
static int element_in(const char *text) {
	const char *first = NULL;
	int is = -1;
	for (int i = 0; text && i < COUNT(elements); ++i) {
		const char *at = strstr(text, elements[i].word);
		if (at && (!first || at < first)) { first = at; is = elements[i].is; }
	}
	return is;
}

/* the frames he says: "return 20", or its name's ("CARD_CHARGE_TIME = 90"); 0 another way */
static int frames_in(const char *text, const char *asks) {
	const char *kept = strstr(text, "CARD_CHARGE_TIME = ");
	const int n = kept && strstr(asks, "return CARD_CHARGE_TIME") ? atoi(kept + sizeof "CARD_CHARGE_TIME = " - 1) : 0;
	if (n) return n;
	for (const char *p = asks; (p = strstr(p, "return ")) != NULL;) {
		char *end;
		const long v = strtol(p += sizeof "return " - 1, &end, 10);
		if (end > p && (*end == '\n' || *end == '\r' || *end == ' ') && !strchr("+-*/", end[*end == ' ']) && v > 0) return (int)v;
	}
	return 0;
}

bool crossmod_holds(Crossmod *m, const char *text, const char *asks, const char *does) {
	int row = 0;
	for (int i = 0; i < COUNT(holds) && !row; ++i)
		if (strstr(does, holds[i].word) && (!holds[i].also || strstr(text, holds[i].also)) && draws(m, holds[i].strike)) row = i + 1;
	const CrossmodHold *h = crossmod_hold(row);
	if (!h) return false;
	/* (one in a function of its own, beside it) */
	int element = element_in(asks), time = frames_in(text, asks);
	if (element < 0) element = h->element;
	m->holds = (CrossmodHolding){ (uint8_t)row, (uint8_t)element, (uint8_t)(time >= 5 && time <= 200 ? time : h->time) };
	m->chips = CROSSMOD_HELD_ELEMENT;
	m->boss[CROSSMOD_ON_CHIP] = (uint8_t)h->strike;
	return true;
}

void crossmod_hold_how(const CrossmodHolding *h, char *out, size_t n) {
	static const char *const words[] = { [FIRE] = "FIRE", [AQUA] = "AQUA", [ELEC] = "ELEC", [WOOD] = "WOOD", [SWORD] = "SWORD", [WIND] = "WIND", [BREAK] = "BREAK", [NONE] = "NULL" };
	const CrossmodHold *is = crossmod_hold(h->row);
	const char *word = h->element < COUNT(words) && words[h->element] ? words[h->element] : "";
	snprintf(out, n, is && is->uses && is->strike ? "+ HELD %s CHIP" : "HOLD %s CHIP", word);
}

const char *crossmod_hold_name(const CrossmodHolding *h) { return crossmod_hold(h->row) ? crossmod_hold(h->row)->name : ""; }

/* ---- B and back ---- */

static const struct { const char *word; CrossmodSpecial is; CrossmodCharged own; } specials[] = {
	{ "create_antidamage", CROSSMOD_ANTIDMG, CROSSMOD_SHOT }, { "shield_reflect", CROSSMOD_REFLECT, CROSSMOD_SHOT },
	{ "WindBlst", CROSSMOD_OWN_SPECIAL, CROSSMOD_GUST }, { "create_special_action(", CROSSMOD_OWN_SPECIAL, CROSSMOD_GRENADES },
	{ "burst_action(", CROSSMOD_OWN_SPECIAL, CROSSMOD_BURST }, { "\"vine.png\"", CROSSMOD_OWN_SPECIAL, CROSSMOD_VINES },
};

void crossmod_special(Crossmod *m, const char *text) {
	if (!strstr(text, "player.special_attack_func = ")) return;
	for (int i = 0; i < COUNT(specials); ++i) {
		const CrossmodStrike *s = crossmod_strike(specials[i].own);
		if (!strstr(text, specials[i].word) || (s && (!draws(m, specials[i].own) || (s->pose && !crossmod_state(m, s->pose))))) continue;
		m->special = specials[i].is;
		m->boss[CROSSMOD_ON_LEFT] = (uint8_t)specials[i].own;
		return;
	}
}

const char *crossmod_special_name(CrossmodSpecial s, CrossmodCharged own) {
	return s == CROSSMOD_ANTIDMG ? "Anti-damage" : s == CROSSMOD_REFLECT ? "Reflect" : s == CROSSMOD_OWN_SPECIAL && crossmod_strike(own) ? crossmod_strike(own)->name : "";
}

void crossmod_special_power(CrossmodSpecial s, CrossmodCharged own, int *base, int *rate) {
	const CrossmodStrike *o = s == CROSSMOD_OWN_SPECIAL ? crossmod_strike(own) : NULL;
	*base = o ? o->base : s == CROSSMOD_REFLECT ? 30 : 0;
	*rate = o ? o->rate : s == CROSSMOD_NO_SPECIAL ? 0 : 10;
}
