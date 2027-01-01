/* crossmod_traits.h. What counts is what the script does itself as the
 * character is made, player_init's own lines: what it does in a function
 * it only sets up there (a form's, an attack's) is not built in. */
#include "crossmod_traits.h"

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define COUNT(a) (sizeof (a) / sizeof *(a))
#define HEALTH_OWN 1000   /* a character's of the Hub OS, MegaMan's 100 here */
#define BOOST_MOST 5

static bool letter(char c) { return isalnum((unsigned char)c) || c == '_'; }

static bool word_is(const char *p, size_t n, const char *w) { return strlen(w) == n && !strncmp(p, w, n); }

/* player_init's own lines of `lua`, the functions in it and the comments left out; "" none, NULL without memory */
static char *own_lines(const char *lua) {
	char *out = malloc(strlen(lua) + 1), *o = out;
	if (!out) return NULL;
	const char *p = strstr(lua, "function player_init(");
	int depth = p ? 1 : 0;
	if (p) p += sizeof "function" - 1;
	while (p && *p && depth) {
		if (p[0] == '-' && p[1] == '-') {
			bool block = p[2] == '[' && p[3] == '[';
			const char *end = strstr(p, block ? "]]" : "\n");
			p = end ? end + (block ? 2 : 0) : p + strlen(p);
			continue;
		}
		size_t n = 1;
		if (*p == '"' || *p == '\'') {
			while (p[n] && p[n] != *p && p[n] != '\n') ++n;
			if (p[n]) ++n;
		} else if (letter(*p)) {
			while (letter(p[n])) ++n;
			if (word_is(p, n, "function") || word_is(p, n, "if") || word_is(p, n, "do") || word_is(p, n, "repeat")) ++depth;
			if (word_is(p, n, "end") || word_is(p, n, "until")) --depth;
		}
		if (depth == 1) { memcpy(o, p, n); o += n; }
		p += n;
	}
	*o = 0;
	return out;
}

/* the number the line of `toml` that begins with `key` sets, `none` without one */
static int set_to(const char *toml, const char *key, int none) {
	size_t n = strlen(key);
	for (const char *l = toml; l; l = strchr(l, '\n') ? strchr(l, '\n') + 1 : NULL) {
		if (strncmp(l, key, n)) continue;
		const char *p = l + n;
		while (*p == ' ') ++p;
		if (*p == '=') return atoi(p + 1);
	}
	return none;
}

static int within(int v, int least, int most) { return v < least ? least : v > most ? most : v; }

/* how many of a program of the Hub OS's, by the end of its name, the lines give him */
static int given(const char *own, const char *name) {
	int sum = 0;
	for (const char *p = own; (p = strstr(p, "boost_augment(\"")) != NULL;) {
		p += sizeof "boost_augment(\"" - 1;
		size_t len = strcspn(p, "\"\n"), n = strlen(name);
		const char *to = p + len;
		if (len < n || *to != '"' || strncmp(to - n, name, n)) continue;
		to += strcspn(to, ",\n)");
		if (*to == ',') sum += atoi(to + 1);
	}
	return sum;
}

static unsigned element_bit(const char *p) {
	static const char *const names[] = { "None", "Fire", "Aqua", "Elec", "Wood" };
	for (unsigned e = 1; p && e < COUNT(names); ++e)
		if (!strncmp(p, names[e], strlen(names[e]))) return 1u << e;
	return 0;
}

/* a rule of his ("local x = AuxProp.new():..." then "player:add_aux_prop(x)"), its text `rule` */
static void rule_of(const char *rule, CrossmodTraits *t) {
	static const char hit[] = "require_hit_element(Element.";
	if (strstr(rule, "declare_immunity(Hit.Flinch)")) t->has |= TRAIT_ARMOR;
	if (!strstr(rule, "increase_hit_damage(\"DAMAGE\")")) return;
	const char *by = strstr(rule, hit);
	if (by) t->weak |= (uint8_t)element_bit(by + sizeof hit - 1);
	else t->has |= TRAIT_TWICE;
}

/* each such rule in `text` he is given */
static void rules(const char *text, void (*take)(const char *rule, CrossmodTraits *t), CrossmodTraits *t) {
	static const char made[] = "AuxProp.new()";
	for (const char *p = text; (p = strstr(p, made)) != NULL; p += sizeof made - 1) {
		const char *name = p, *end = strstr(p, "add_aux_prop("), *next = strstr(p + 1, made);
		while (name > text && !letter(name[-1])) --name;
		const char *from = name;
		while (from > text && letter(from[-1])) --from;
		char add[64];
		snprintf(add, sizeof add, "add_aux_prop(%.*s)", (int)(name - from), from);
		if (name == from || !end || !strstr(p, add)) continue;
		if (next && next < end) end = next;
		char *rule = malloc((size_t)(end - p) + 1);
		if (!rule) return;
		memcpy(rule, p, (size_t)(end - p));
		rule[end - p] = 0;
		take(rule, t);
		free(rule);
	}
}

static void dark_rule(const char *rule, CrossmodTraits *t) {
	if (strstr(rule, "CardClass.Dark") && strstr(rule, "set_health(player:health() +")) t->has |= TRAIT_DARK_HEALS;
}

static void by_script(const char *lua, CrossmodTraits *t) {
	static const struct { const char *name; unsigned is; } programs[] = {
		{ ".SuperArmor", TRAIT_ARMOR }, { ".FloatShoes", TRAIT_FLOAT }, { ".AirShoes", TRAIT_AIR }, { ".UnderShirt", TRAIT_SHIRT },
		{ ".FirstBarrier", TRAIT_BARRIER }, { ".Shield", TRAIT_SHIELD }, { ".IgnoreNegativeTileEffects", TRAIT_FLOAT },
	};
	char *own = own_lines(lua);
	if (!own) return;
	for (size_t i = 0; i < COUNT(programs); ++i)
		if (given(own, programs[i].name) > 0) t->has |= programs[i].is;
	if (strstr(own, "player:ignore_negative_tile_effects()") || strstr(own, "player:ignore_negative_tile_effects(true)")) t->has |= TRAIT_FLOAT;
	int hand = given(own, ".Hand+") - given(own, ".Bugs.Custom-");
	static const char boost[] = "player:boost_hand_size(";
	for (const char *p = own; (p = strstr(p, boost)) != NULL; p += sizeof boost - 1) hand += atoi(p + sizeof boost - 1);
	t->hand = (int8_t)within(hand, -BOOST_MOST, BOOST_MOST);
	rules(own, rule_of, t);
	/* (what a rule does as it comes up is a function's: the whole script's) */
	rules(lua, dark_rule, t);
	if (strstr(own, "require_tile_state(TileState.Poison)") && strstr(lua, "IgnoreNegativeTileEffects")) t->has |= TRAIT_NO_POISON;
	if (strstr(lua, "math.random(") && strstr(lua, "FirstBarrier") && strstr(lua, ".Bugs.")) t->has |= TRAIT_BUGS;
	free(own);
}

/* the element player_init sets him, a bit, 0 none */
static unsigned script_element(const char *lua) {
	static const char element[] = "player:set_element(Element.";
	char *own = own_lines(lua);
	const char *p = own ? strstr(own, element) : NULL;
	unsigned e = p ? element_bit(p + sizeof element - 1) : 0;
	free(own);
	return e;
}

/* ... and the one his package's line names ("aqua", in any letters) */
static unsigned package_element(const char *toml) {
	static const char *const names[] = { "", "fire", "aqua", "elec", "wood" };
	static const char key[] = "element";
	for (const char *l = toml; l; l = strchr(l, '\n') ? strchr(l, '\n') + 1 : NULL) {
		if (strncmp(l, key, sizeof key - 1)) continue;
		const char *p = l + sizeof key - 1;
		while (*p == ' ' || *p == '=' || *p == '"' || *p == '\'') ++p;
		for (unsigned e = 1; e < COUNT(names); ++e) {
			size_t i = 0;
			while (names[e][i] && (p[i] | 0x20) == names[e][i]) ++i;
			if (!names[e][i]) return 1u << e;
		}
	}
	return 0;
}

void crossmod_traits_of(const char *toml, const char *lua, CrossmodTraits *t) {
	*t = (CrossmodTraits){ .hp = 100 };
	if (toml) {
		int health = within(set_to(toml, "health", HEALTH_OWN), HEALTH_OWN / 10, 2 * HEALTH_OWN), dark = set_to(toml, "dark_boost", 0);
		t->hp = (uint8_t)((health * 10 / HEALTH_OWN + (health * 10 % HEALTH_OWN >= HEALTH_OWN / 2)) * 10);
		t->mega = (int8_t)within(set_to(toml, "mega_boost", 0), -BOOST_MOST, BOOST_MOST);
		t->giga = (int8_t)within(set_to(toml, "giga_boost", 0), -BOOST_MOST, BOOST_MOST);
		t->dark = (uint8_t)within(dark, 0, 4);
		if (dark <= -3) t->has |= TRAIT_NO_DARK;   /* (his Hub's limit is three) */
	}
	if (lua) by_script(lua, t);
	/* (an element of his own is weak to the one that beats it, as a
	 * virus's is: his script's, else the one his package names) */
	unsigned e = lua ? script_element(lua) : 0;
	if (!e && toml) e = package_element(toml);
	if (e) t->weak |= (uint8_t)(e == 1u << 4 ? 1u << 1 : e << 1);
}

bool crossmod_traits_any(const CrossmodTraits *t) { return t->has || t->hand || t->mega || t->giga || t->dark || t->weak || t->hp != 100; }

/* the next row of `out`, past `most` only counted */
static void row(TraitRow *out, int most, int *n, const char *how, const char *name) {
	if (*n < most) {
		snprintf(out[*n].name, sizeof out->name, "%s", name);
		out[*n].how = how;
	}
	++*n;
}

int crossmod_traits_rows(const CrossmodTraits *t, TraitRow *out, int most) {
	static const struct { unsigned is; const char *name, *how; } words[] = {
		{ TRAIT_TWICE, "2x damage", "FROM EACH HIT" }, { TRAIT_ARMOR, "SuperArmor", "NO FLINCHING" }, { TRAIT_FLOAT, "FloatShoes", "NO PANEL EFFECTS" },
		{ TRAIT_AIR, "AirShoes", "CROSSES HOLES" }, { TRAIT_SHIRT, "UnderShirt", "LEAVES 1 HP" }, { TRAIT_BARRIER, "1stBarrier", "AT THE START" },
		{ TRAIT_SHIELD, "Shield", "B + LEFT" }, { TRAIT_NO_POISON, "Poison-proof", "NO POISON PANELS" }, { TRAIT_BUGS, "Random bugs", "EACH BATTLE" },
		{ TRAIT_NO_DARK, "No DarkChips", "" }, { TRAIT_DARK_HEALS, "DarkChips heal", "10% HP" },
	};
	static const char *const weak[] = { "", "Fire x2", "Aqua x2", "Elec x2", "Wood x2" };
	const struct { int by; const char *of, *how; } limits[] = {
		{ t->hand, "Custom", "CHIPS TO PICK" }, { t->mega, "Mega", "IN THE FOLDER" }, { t->giga, "Giga", "IN THE FOLDER" }, { t->dark, "DarkChips", "FROM THE START" },
	};
	char s[16];
	int n = 0;
	if (t->hp != 100) { snprintf(s, sizeof s, "%d HP", t->hp); row(out, most, &n, "NOT 100", s); }
	for (size_t i = 0; i < COUNT(words); ++i)
		if (t->has & words[i].is) row(out, most, &n, words[i].how, words[i].name);
	for (size_t i = 0; i < COUNT(limits); ++i)
		if (limits[i].by) { snprintf(s, sizeof s, "%s%+d", limits[i].of, limits[i].by); row(out, most, &n, limits[i].how, s); }
	for (unsigned e = 1; e < COUNT(weak); ++e)
		if (t->weak >> e & 1) row(out, most, &n, "WEAKNESS", weak[e]);
	return n;
}

const char *crossmod_traits_say(char *buf, size_t n, const CrossmodTraits *t) {
	TraitRow rows[TRAIT_ROWS];
	const int k = crossmod_traits_rows(t, rows, TRAIT_ROWS);
	size_t at = 0;
	buf[0] = 0;
	for (int i = 0; i < k && i < TRAIT_ROWS && at < n; ++i) at += (size_t)snprintf(buf + at, n - at, "%s%s", i ? ", " : "", rows[i].name);
	return buf;
}
