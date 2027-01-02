/* What a mod's character does with a charge (crossmod.h), by its script's
 * words alone: which cards and files of its own its charged attack names.
 * Nothing of the script is run. */
#include "crossmod.h"
#include "crossmod_chips.h"
#include "crossmod_strike.h"

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define CROSSMOD_RATE_MOST 20   /* (BN6's own is 10) */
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

static bool letter(char c) { return isalnum((unsigned char)c) || c == '_'; }

/* the name that ends before `end`, no further back than `from`, into `out` */
static void word_before(const char *from, const char *end, char *out, size_t n) {
	while (end > from && end[-1] == ' ') --end;
	const char *at = end;
	while (at > from && letter(at[-1])) --at;
	snprintf(out, n, "%.*s", (int)(end - at), at);
}

/* whether the function named at `p` is set on a form he changes into, not on him ("dive.x_func", and "dive = player:create_form()") */
static bool a_forms(const char *lua, const char *p) {
	char who[32], made[64];
	if (p == lua || p[-1] != '.') return false;
	word_before(lua, p - 1, who, sizeof who);
	snprintf(made, sizeof made, "%s = player:create_form(", who);
	return strstr(lua, made) != NULL;
}

/* his own function set as `name`, to where the next that is set is, its end put there; NULL none */
static char *body(char *lua, const char *name, char **end, char *was) {
	char *p = strstr(lua, name);
	while (p && a_forms(lua, p)) p = strstr(p + 1, name);
	if (!p) return NULL;
	p += strlen(name);
	*end = strstr(p, "_func = ");
	if (!*end) *end = p + strlen(p);
	*was = **end;
	**end = 0;
	return p;
}

/* the cards of the Hub OS with an attack BN6, or BN4 beside it, has too, or one near it */
static const struct { const char *card; CrossmodCharged is; } cards[] = {
	{ "Class99.Hidden.014", CROSSMOD_SHOOTING }, { "TrplBust", CROSSMOD_SHOOTING },
	{ "HelzRoln", CROSSMOD_ROLLING }, { "HellsRol", CROSSMOD_ROLLING }, { "Bubbler", CROSSMOD_BUBBLER },
	/* (and files of a mod's own) */
	{ "buster_shooting.lua", CROSSMOD_SHOOTING }, { "helz_rolling.lua", CROSSMOD_ROLLING }, { "blightwave", CROSSMOD_WAVE }, { "BlghtWav", CROSSMOD_WAVE },
};

/* the first named in `text` */
static CrossmodCharged card_in(const char *text) {
	const char *first = NULL;
	CrossmodCharged is = CROSSMOD_SHOT;
	for (size_t i = 0; i < COUNT(cards); ++i) {
		const char *at = strstr(text, cards[i].card);
		if (at && (!first || at < first)) { first = at; is = cards[i].is; }
	}
	return is;
}

/* whether `text` has the whole word */
static bool says(const char *text, const char *word) {
	size_t n = strlen(word);
	for (const char *p = text; n && (p = strstr(p, word)) != NULL; p += n)
		if ((p == text || !letter(p[-1])) && !letter(p[n])) return true;
	return false;
}

/* the one kept in a name of the script's ("local bubbler = ...Bubbler")) that `text` uses */
static CrossmodCharged card_kept(const char *lua, const char *text) {
	for (size_t i = 0; i < COUNT(cards); ++i)
		for (const char *at = lua; (at = strstr(at, cards[i].card)) != NULL; ++at) {
			const char *line = at, *set;
			char name[32];
			while (line > lua && line[-1] != '\n') --line;
			set = strchr(line, '=');
			if (!set || set > at) continue;
			word_before(line, set, name, sizeof name);
			if (says(text, name)) return cards[i].is;
		}
	return CROSSMOD_SHOT;
}

/* MegaMan's shot in `text`, its damage an Attack ("attack_level())*16"): 0 where it says none */
static uint8_t rate_in(const char *text) {
	const char *p = strstr(text, "Buster.new("), *end = p ? strchr(p, '\n') : NULL;
	p = p ? strstr(p, "attack_level()") : NULL;
	p = p ? strchr(p, '*') : NULL;
	if (!p || (end && p > end)) return 0;
	int rate = atoi(p + 1);
	return (uint8_t)(rate < 0 ? 0 : rate > CROSSMOD_RATE_MOST ? CROSSMOD_RATE_MOST : rate);
}

/* (a sword's is its slash, whatever its script names: his gun's shot where that is drawn, and the slash his combo's last) */
static void charged_by(Crossmod *m, char *lua) {
	char *end, was, *f = m->kind == CROSSMOD_SWORD ? NULL : body(lua, "charged_attack_func", &end, &was);
	if (!f) return;
	char *own = malloc(strlen(f) + 1);
	if (own) strcpy(own, f);
	*end = was;
	if (!own) return;
	/* (of two forms' the first, the one he starts in) */
	m->charged = card_in(own);
	if (m->charged == CROSSMOD_SHOT) m->charged = card_kept(lua, own);
	if (m->charged == CROSSMOD_SHOT) m->rate = rate_in(own);
	free(own);
	if (m->charged == CROSSMOD_SHOT && !m->rate) m->charged = crossmod_strike_of(m, lua);
}

/* ... a copy of it, NULL none */
static char *taken(char *lua, const char *name) {
	char *end, was, *f = body(lua, name, &end, &was), *own = f ? malloc(strlen(f) + 1) : NULL;
	if (own) strcpy(own, f);
	if (f) *end = was;
	return own;
}

void crossmod_moves(Crossmod *m, const char *lua) {
	char *text = lua ? bare(lua) : NULL, *end, was;
	const bool combo = crossmod_combo(m);
	m->charged = m->kind != CROSSMOD_SWORD || (combo && crossmod_move(m, CROSSMOD_MOVE_GUN_CHARGED)) ? CROSSMOD_SHOT : CROSSMOD_SLASH;
	m->chips = combo ? CROSSMOD_HELD_COMBO : CROSSMOD_HELD_NONE;
	if (!text) return;
	charged_by(m, text);
	crossmod_special(m, text);
	char *asks = taken(text, "calculate_card_charge_time_func"), *f = body(text, "charged_card_func", &end, &was);
	if (f) {
		char *own = malloc(strlen(f) + 1);
		if (own) strcpy(own, f);
		*end = was;
		/* (a cannon and a sword in files of its own, or Hell's Rolling) */
		if (own && strstr(own, "Element.None") && strstr(own, "Element.Sword")) {
			if (strstr(text, "cannon.lua") && strstr(text, "sword.lua")) m->chips = CROSSMOD_HELD_CHIPS;
		} else if (own && (card_in(own) == CROSSMOD_ROLLING || card_kept(text, own) == CROSSMOD_ROLLING)) m->chips = CROSSMOD_HELD_ROLLING;
		if (own && m->chips == CROSSMOD_HELD_NONE) (void)crossmod_holds(m, text, asks ? asks : "", own);
		free(own);
	}
	free(asks);
	free(text);
}
