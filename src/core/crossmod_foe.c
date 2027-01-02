/* crossmod.h's encounters. One's own script names its character's folder
 * ("Engine.define_character(id, _modpath.."StarMan")"), whose script loads
 * the pictures, says by rank how strong it is and puts together an
 * animation of pictures that are states of their own
 * (set_state("IDLE", { {duration=10, state="IDLE_1"}, ... })). All of it is
 * read off the lines. Ranks may be a file each that only asks for the
 * character ("requires_character"): nothing is in those to draw. */
#include "crossmod.h"

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "crossmod_parts.h"
#include "crossmod_strike.h"

#define NAME 96

/* `call` in the script where it is no comment, from `from` on */
static const char *said(const char *lua, const char *from, const char *call) {
	while (from && (from = strstr(from, call)) != NULL && !mod_live(lua, from)) from += strlen(call);
	return from;
}

/* the encounter's script, where it has its character with it: its folder in `dir`, NULL none */
static char *encounter(const char *path, char dir[NAME]) {
	static const char defines[] = "define_character(";
	size_t n = 0;
	char *lua = (char *)mod_file(path, "entry.lua", TEXT_MOST, &n);
	const char *p = lua && strstr(lua, "function package_build(") ? said(lua, lua, defines) : NULL;
	/* (after its id, and the "_modpath" the folder is under) */
	if (p) p = strchr(p, ',');
	if (p && mod_file_at(p, "", dir, NAME) && dir[0]) return lua;
	free(lua);
	return NULL;
}

bool crossmod_foe_there(const char *path) {
	char dir[NAME], *lua = encounter(path, dir);
	free(lua);
	return lua != NULL;
}

/* its character's own script */
static char *script_of(const char *path, const char *dir) {
	char file[NAME + 16];
	size_t n = 0;
	snprintf(file, sizeof file, "%s/entry.lua", dir);
	return (char *)mod_file(path, file, TEXT_MOST, &n);
}

/* what he is called, by his own script, else by his folder */
static void called(const char *lua, const char *dir, char *name, size_t n) {
	const char *p = lua ? said(lua, lua, "self:set_name(") : NULL;
	char s[NAME];
	if (!p || !mod_file_at(p, "", s, sizeof s) || !s[0]) snprintf(s, sizeof s, "%s", strrchr(dir, '/') ? strrchr(dir, '/') + 1 : dir);
	snprintf(name, n, "%.*s", CROSSMOD_NAME, s);
}

void crossmod_foe_name(const char *path, char *name, size_t n) {
	char dir[NAME], *mob = encounter(path, dir), *lua = mob ? script_of(path, dir) : NULL;
	name[0] = 0;
	if (mob) called(lua, dir, name, n);
	free(lua);
	free(mob);
}

/* where the script is about `rank` alone ("rank == Rank.SP then"), NULL nowhere */
static const char *about(const char *lua, CrossmodRank rank) {
	static const char *const words[CROSSMOD_RANKS] = { "Rank.V1 then", "Rank.V2 then", "Rank.V3 then", "Rank.SP then" };
	return said(lua, lua, words[rank]);
}

/* ... as far as the next rank's */
static const char *about_end(const char *from) {
	const char *next = strstr(from + 1, "Rank."), *end = strstr(from, "\n    end");
	return next && (!end || next < end) ? next : end ? end : from + strlen(from);
}

/* the file the script gives `call`, there or in a name it is kept in, which `rank`'s own lines may set anew */
static bool file_of(const char *lua, const char *call, const char *ends, CrossmodRank rank, char *out, size_t n) {
	for (const char *p = lua; (p = said(lua, p, call)) != NULL; p += strlen(call)) {
		const char *by = p + strlen(call), *own = about(lua, rank), *own_end = own ? about_end(own) : NULL;
		size_t len = 0;
		if (mod_file_at(by, ends, out, n)) return true;
		while (isalnum((unsigned char)by[len]) || by[len] == '_') ++len;
		if (!len || len >= 48) continue;
		char name[48];
		bool found = false;
		snprintf(name, sizeof name, "%.*s", (int)len, by);
		for (const char *q = lua; (q = said(lua, q, name)) != NULL; q += len) {
			const char *v = q + len + strspn(q + len, " \t");
			const bool his = own && q > own && q < own_end;
			if ((q > lua && (isalnum((unsigned char)q[-1]) || q[-1] == '_')) || v[0] != '=' || v[1] == '=' || (found && !his)) continue;
			/* (the first, but for the rank's) */
			found |= mod_file_at(v, ends, out, n);
		}
		if (found) return true;
	}
	return false;
}

/* a number `key` is set to between `from` and `to`, 0 none */
static int number_in(const char *lua, const char *from, const char *to, const char *key) {
	const char *p = from ? said(lua, from, key) : NULL;
	if (!p || (to && p > to)) return 0;
	p += strlen(key);
	p += strspn(p, " \t=(");
	const long v = strtol(p, NULL, 10);
	return v < 0 || v > 9999 ? 0 : (int)v;
}

/* how strong each rank is, one that does not say as the one before it */
static void ranked(Crossmod *m, const char *lua, const char *mob) {
	const char *const first = about(lua, CROSSMOD_V1);
	CrossmodRanked r = { (uint16_t)number_in(mob, mob, NULL, "set_health"), (uint16_t)number_in(mob, mob, NULL, "set_attack"),
		(uint16_t)number_in(lua, lua, first, "base_idle_speed") };
	for (int i = 0; i < CROSSMOD_RANKS; ++i) {
		const char *from = about(lua, (CrossmodRank)i), *to = from ? about_end(from) : NULL;
		const int hp = number_in(lua, from, to, "set_health"), hit = number_in(lua, from, to, "self.damage ="), idle = number_in(lua, from, to, "base_idle_speed");
		if (hp) r.hp = (uint16_t)hp;
		if (hit) r.hit = (uint16_t)hit;
		if (idle) r.idle = (uint16_t)idle;
		m->ranks[i] = r;
	}
}

/* ---- his states ---- */

static CrossmodState *exactly(Crossmod *m, const char *name) {
	for (int i = 0; i < m->nstates; ++i)
		if (m->states[i].n && !strcmp(m->states[i].name, name)) return &m->states[i];
	return NULL;
}

/* a state of none yet, NULL without room or where there is one */
static CrossmodState *begun(Crossmod *m, const char *name) {
	if (m->nstates == CROSSMOD_STATES || exactly(m, name)) return NULL;
	CrossmodState *s = &m->states[m->nstates++];
	*s = (CrossmodState){ .first = (uint16_t)m->nframes };
	snprintf(s->name, sizeof s->name, "%s", name);
	return s;
}

/* ... the pictures of `from` on its end, each for `time` frames (0 as long as it has) */
static void onto(Crossmod *m, CrossmodState *s, const CrossmodState *from, int time) {
	for (int i = 0; from && i < from->n && m->nframes < CROSSMOD_FRAMES; ++i, ++s->n) {
		m->frames[m->nframes] = m->frames[from->first + i];
		if (time > 0) m->frames[m->nframes].time = (uint16_t)time;
		++m->nframes;
	}
}

/* the animations the script puts together */
static void composed(Crossmod *m, const char *lua) {
	static const char sets[] = ":set_state(\"", lasts[] = "duration=", shows[] = "state=\"";
	for (const char *p = lua; (p = said(lua, p, sets)) != NULL;) {
		char name[32], of[32];
		p += sizeof sets - 1;
		const size_t len = strcspn(p, "\"\n");
		const char *list = p + len;
		if (len >= sizeof name || strncmp(list, "\", {", 4)) continue;
		snprintf(name, sizeof name, "%.*s", (int)len, p);
		const char *end = strstr(list, "})");
		CrossmodState *s = end ? begun(m, name) : NULL;
		for (const char *q = list; s && (q = said(lua, q, lasts)) != NULL && q < end; ++q) {
			const char *what = strstr(q, shows), *line = q + strcspn(q, "\n");
			if (!what || what > line) continue;
			what += sizeof shows - 1;
			snprintf(of, sizeof of, "%.*s", (int)strcspn(what, "\"\n"), what);
			onto(m, s, exactly(m, of), atoi(q + sizeof lasts - 1));
		}
	}
}

/* ... and those it has numbered pictures of but lists elsewhere: "FLINCH" of FLINCH_1 on */
static void numbered(Crossmod *m, const char *name, const char *as) {
	char of[40];
	const CrossmodState *one = exactly(m, name);
	CrossmodState *s = begun(m, as);
	if (!s) return;
	if (one) { onto(m, s, one, 0); return; }
	for (int i = 1; i < 32; ++i) {
		snprintf(of, sizeof of, "%s_%d", name, i);
		const CrossmodState *from = exactly(m, of);
		if (!from) break;
		onto(m, s, from, 0);
	}
}

/* ---- what leaves him ---- */

/* the sheet beside his own that a move of his needs ("stararrow:0": gfx/stararrow.png, its state "0"), its states by that name */
static void thing_of(Crossmod *m, const char *path, const char *dir, const char *lua, const char *thing) {
	char ends[48], file[NAME], at[2 * NAME + sizeof ".animation"];
	const int stem = (int)strcspn(thing, ":");
	size_t n = 0;
	if (crossmod_thing(m, thing)) return;
	snprintf(ends, sizeof ends, "/%.*s.png", stem, thing);
	const char *p = lua;
	while ((p = said(lua, p, "load_texture(")) != NULL && !mod_file_at(p, ends, file, sizeof file)) ++p;
	if (!p) return;
	snprintf(at, sizeof at, "%s/%s", dir, file);
	Crossmod *o = calloc(1, sizeof *o);
	if (o) o->sheet = mod_picture(path, at, &o->w, &o->h);
	memcpy(strrchr(at, '.'), ".animation", sizeof ".animation");
	char *text = o && o->sheet ? (char *)mod_file(path, at, TEXT_MOST, &n) : NULL;
	if (text) mod_animation(o, text);
	const int first = text && m->nstates + o->nstates <= CROSSMOD_STATES ? mod_joined(m, o) : -1;
	for (int i = 0; first >= 0 && i < o->nstates; ++i) {
		CrossmodState *s = &m->states[m->nstates++];
		*s = (CrossmodState){ .first = (uint16_t)(first + o->states[i].first), .n = o->states[i].n };
		snprintf(s->name, sizeof s->name, "%.*s:%.8s", stem < 20 ? stem : 20, thing, o->states[i].name);
	}
	free(text);
	crossmod_free(o);
}

/* the sheet's shades in the rank's colours */
static void coloured(Crossmod *m, const char *path, const char *dir, const char *lua, CrossmodRank rank) {
	char file[NAME], at[2 * NAME];
	int w = 0, h = 0;
	if (!file_of(lua, "store_base_palette(", ".png", rank, file, sizeof file) && !file_of(lua, ":set_palette(", ".png", rank, file, sizeof file)) return;
	snprintf(at, sizeof at, "%s/%s", dir, file);
	uint8_t *pal = mod_picture(path, at, &w, &h);
	for (size_t i = 0, n = (size_t)m->w * (size_t)m->h; pal && i < n; ++i) {
		uint8_t *p = m->sheet + 4 * i;
		if (p[3] && p[0] < w * h) memcpy(p, pal + 4 * p[0], 3);
	}
	free(pal);
}

static bool drawn(Crossmod *m, const char *path, const char *dir, const char *lua, CrossmodRank rank) {
	char file[NAME], at[2 * NAME];
	size_t n = 0;
	if (!file_of(lua, "self:set_texture(", ".png", rank, file, sizeof file)) return false;
	snprintf(at, sizeof at, "%s/%s", dir, file);
	m->sheet = mod_picture(path, at, &m->w, &m->h);
	if (!m->sheet || !file_of(lua, ":load(", ".animation", rank, file, sizeof file)) return false;
	coloured(m, path, dir, lua, rank);
	snprintf(at, sizeof at, "%s/%s", dir, file);
	char *text = (char *)mod_file(path, at, TEXT_MOST, &n);
	if (text) mod_animation(m, text);
	free(text);
	return m->nframes > 0;
}

Crossmod *crossmod_foe_read(const char *path, CrossmodRank rank) {
	static const char *const things[] = { "stararrow:0", "kirakirameteor:0", "moondance:0" };
	char dir[NAME], *mob = encounter(path, dir), *lua = mob ? script_of(path, dir) : NULL;
	Crossmod *m = lua ? calloc(1, sizeof *m) : NULL;
	bool ok = m && drawn(m, path, dir, lua, rank);
	if (ok) {
		called(lua, dir, m->name, sizeof m->name);
		composed(m, lua);
		numbered(m, "IDLE", "IDLE");
		numbered(m, "WARP", "MOVE");
		numbered(m, "FLINCH", "HIT");
		ranked(m, lua, mob);
		for (size_t i = 0; i < sizeof things / sizeof *things; ++i) thing_of(m, path, dir, lua, things[i]);
		crossmod_strike_boss(m, lua);
		ok = crossmod_state(m, "IDLE") != NULL;
	}
	if (!ok) { crossmod_free(m); m = NULL; }
	free(lua);
	free(mob);
	return m;
}
