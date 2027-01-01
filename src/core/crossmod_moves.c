/* What a mod's character does with a charge (crossmod.h), by its script's
 * words alone: which cards and files of its own its charged attack names.
 * Nothing of the script is run. */
#include "crossmod.h"

#include <stdlib.h>
#include <string.h>

#define COUNT(a) (sizeof (a) / sizeof *(a))

/* the script with its comments blank, NULL without memory */
static char *bare(const char *lua) {
	size_t n = strlen(lua);
	char *out = malloc(n + 1);
	if (!out) return NULL;
	memcpy(out, lua, n + 1);
	for (char *p = out; (p = strstr(p, "--")) != NULL;)
		for (; *p && *p != '\n'; ++p) *p = ' ';
	return out;
}

/* the function set as `name`, to where the next of the player's is, its end put there; NULL none */
static char *body(char *lua, const char *name, char **end, char *was) {
	char *p = strstr(lua, name);
	if (!p) return NULL;
	p += strlen(name);
	*end = strstr(p, "_func = ");
	if (!*end) *end = p + strlen(p);
	*was = **end;
	**end = 0;
	return p;
}

/* the cards of the Hub OS with an attack BN6 has too */
static CrossmodCharged card_in(const char *text) {
	static const struct { const char *card; CrossmodCharged is; } cards[] = {
		{ "Class99.Hidden.014", CROSSMOD_SHOOTING }, { "TrplBust", CROSSMOD_SHOOTING },
		{ "HelzRoln", CROSSMOD_ROLLING }, { "HellsRol", CROSSMOD_ROLLING },
	};
	const char *first = NULL;
	CrossmodCharged is = CROSSMOD_SHOT;
	for (size_t i = 0; i < COUNT(cards); ++i) {
		const char *at = strstr(text, cards[i].card);
		if (at && (!first || at < first)) { first = at; is = cards[i].is; }
	}
	return is;
}

void crossmod_moves(Crossmod *m, const char *lua) {
	char *text = lua ? bare(lua) : NULL, *end, was;
	m->charged = m->kind == CROSSMOD_SWORD ? CROSSMOD_SLASH : CROSSMOD_SHOT;
	if (!text) return;
	char *f = body(text, "charged_attack_func", &end, &was);
	if (f) {
		/* (of two forms' the first, the one he starts in) */
		if (m->kind != CROSSMOD_SWORD) m->charged = card_in(f);
		*end = was;
	}
	/* (a cannon and a sword in files of its own, for a chip held) */
	f = body(text, "charged_card_func", &end, &was);
	if (f) {
		m->chips = strstr(f, "Element.None") && strstr(f, "Element.Sword");
		*end = was;
		m->chips = m->chips && strstr(text, "cannon.lua") && strstr(text, "sword.lua");
	}
	free(text);
}
