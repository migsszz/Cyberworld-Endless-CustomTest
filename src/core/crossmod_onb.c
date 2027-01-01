/* crossmod_onb.h. What the script sets as it is loaded ("package:set_..."
 * and "player:set_...") is read off its lines: a text there, or the name of
 * a local that holds one. */
#include "crossmod_onb.h"

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define COUNT(a) (sizeof (a) / sizeof *(a))
#define PACKAGE_MOST 1600

static bool letter(char c) { return isalnum((unsigned char)c) || c == '_'; }

/* the line `p` is in, from its start, NULL for a comment */
static const char *line_of(const char *lua, const char *p) {
	while (p > lua && p[-1] != '\n') --p;
	const char *s = p + strspn(p, " \t");
	return s[0] == '-' && s[1] == '-' ? NULL : p;
}

/* the first text in quotes from `p` to its line's end */
static bool text_in(const char *p, char *out, size_t n) {
	const char *end = p + strcspn(p, "\r\n");
	while (p < end && *p != '"' && *p != '\'') ++p;
	if (p >= end) return false;
	const char quote = *p++;
	size_t len = 0;
	while (p + len < end && p[len] != quote) ++len;
	snprintf(out, n, "%.*s", (int)len, p);
	return true;
}

/* ... that the local `name` is set to */
static bool text_kept(const char *lua, const char *name, size_t len, char *out, size_t n) {
	for (const char *p = lua; len && (p = strstr(p, name)) != NULL; p += len) {
		const char *to = p + len + strspn(p + len, " \t");
		if ((p > lua && letter(p[-1])) || to[0] != '=' || to[1] == '=' || !line_of(lua, p)) continue;
		if (text_in(to, out, n)) return true;
	}
	return false;
}

/* what the script's `setter` is given, "" nothing known */
static void set_by(const char *lua, const char *setter, char *out, size_t n) {
	out[0] = 0;
	for (const char *p = lua; (p = strstr(p, setter)) != NULL; p += strlen(setter)) {
		if (!line_of(lua, p)) continue;
		const char *by = p + strlen(setter);
		char name[48];
		size_t len = 0;
		while (letter(by[len]) && len + 1 < sizeof name) ++len;
		snprintf(name, sizeof name, "%.*s", (int)len, by);
		if (text_in(by, out, n) || text_kept(lua, name, len, out, n)) return;
	}
}

char *onb_package(const char *lua) {
	static const struct { const char *field, *setter; } lines[] = {
		{ "name", "player:set_name(" },
		{ "battle_animation_path", "player:set_animation(" }, { "battle_texture_path", "player:set_texture(" },
		{ "overworld_animation_path", "package:set_overworld_animation_path(" }, { "overworld_texture_path", "package:set_overworld_texture_path(" },
		{ "mugshot_animation_path", "package:set_mugshot_animation_path(" }, { "mugshot_texture_path", "package:set_mugshot_texture_path(" },
		{ "emotions_texture_path", "package:set_emotions_texture_path(" },
	};
	static const char health[] = "player:set_health(";
	if (!strstr(lua, "function package_init(") || !strstr(lua, "function player_init(")) return NULL;
	char *out = malloc(PACKAGE_MOST), said[80];
	if (!out) return NULL;
	size_t at = (size_t)snprintf(out, PACKAGE_MOST, "category = \"player\"\nengine = \"%s\"\n", ONB_ENGINE);
	for (size_t i = 0; i < COUNT(lines); ++i) {
		set_by(lua, lines[i].setter, said, sizeof said);
		if (!said[0] && !i) set_by(lua, "package:declare_package_id(", said, sizeof said);
		if (said[0]) at += (size_t)snprintf(out + at, PACKAGE_MOST - at, "%s = \"%s\"\n", lines[i].field, said);
	}
	const char *p = strstr(lua, health);
	if (p && line_of(lua, p) && isdigit((unsigned char)p[sizeof health - 1])) snprintf(out + at, PACKAGE_MOST - at, "health = %d\n", atoi(p + sizeof health - 1));
	return out;
}

/* ---- its animations ---- */

static CrossmodState *exactly(Crossmod *m, const char *name) {
	for (int i = 0; i < m->nstates; ++i)
		if (m->states[i].n && !strcmp(m->states[i].name, name)) return &m->states[i];
	return NULL;
}

/* A swing `to` of the pictures of `body`, each from the second on with a
 * picture of `arm` where his hilt is; the blade begins at that one's own end */
static void swing(Crossmod *m, const CrossmodState *body, const CrossmodState *arm, const char *to) {
	if (!arm || m->nstates == CROSSMOD_STATES || m->nframes + body->n > CROSSMOD_FRAMES) return;
	CrossmodState *s = &m->states[m->nstates++];
	*s = (CrossmodState){ .first = (uint16_t)m->nframes, .n = body->n };
	snprintf(s->name, sizeof s->name, "%s", to);
	for (int i = 0; i < body->n; ++i) {
		CrossmodFrame *f = &m->frames[m->nframes++];
		*f = m->frames[body->first + i];
		const bool held = i && f->hilt;
		f->hilt = f->blade = f->armed = false;
		if (!held) continue;
		const int k = arm->first + (i - 1 < arm->n ? i - 1 : arm->n - 1);
		const CrossmodFrame *a = &m->frames[k];
		f->armed = true;
		f->arm = (uint16_t)(k + 1);
		f->bx = f->hx;
		f->by = f->hy;
		f->blade = a->blade;
		f->ex = (int16_t)(f->hx + a->ex - a->ox);
		f->ey = (int16_t)(f->hy + a->ey - a->oy);
	}
}

void onb_states(Crossmod *m) {
	CrossmodState *shoot = exactly(m, "PLAYER_SHOOTING"), *sword = exactly(m, "PLAYER_SWORD");
	if (shoot) snprintf(shoot->name, sizeof shoot->name, "PLAYER_SHOOT");
	if (!sword) return;
	/* (every character of its has this one, for a Sword chip: no saber of his own) */
	const int n = m->nstates;
	swing(m, sword, exactly(m, "HILT"), "PLAYER_SWING_HILT");
	swing(m, sword, exactly(m, "HAND"), "PLAYER_SWING_HAND");
	snprintf(sword->name, sizeof sword->name, m->nstates > n ? "PLAYER_SWING" : "PLAYER_SWING_HILT");
	for (int i = 0; i < sword->n; ++i) m->frames[sword->first + i].hilt = false;
}

void swings_held(Crossmod *m) {
	const CrossmodState *body = exactly(m, "CHARACTER_SWING");
	if (!body || exactly(m, "CHARACTER_SWING_HILT")) return;
	swing(m, body, exactly(m, "HILT"), "CHARACTER_SWING_HILT");
	swing(m, body, exactly(m, "HAND"), "CHARACTER_SWING_HAND");
	for (int i = 0; i < body->n; ++i) m->frames[body->first + i].hilt = false;
}

void onb_moods(int w, int h, char text[ONB_MOODS_TEXT]) {
	/* (its Emotion's order; a sheet too low for them all is one window) */
	static const char *const states[] = { "DEFAULT", "SYNCHRO", "ANGER", "EVIL", "ANXIOUS", "TIRED", "EXHAUSTED", "PINCH", "FOCUS", "HAPPY" };
	const int high = h / (int)COUNT(states), n = high < 16 ? 1 : (int)COUNT(states);
	size_t at = 0;
	text[0] = 0;
	for (int i = 0; i < n; ++i)
		at += (size_t)snprintf(text + at, ONB_MOODS_TEXT - at, "animation state=\"%s\"\nframe x=\"0\" y=\"%d\" w=\"%d\" h=\"%d\"\n", states[i], n > 1 ? i * high : 0, w, n > 1 ? high : h);
}
