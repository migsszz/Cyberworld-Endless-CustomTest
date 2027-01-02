/* crossmod.h: the package's few fields, the battle animation's text and the
 * pictures. A mod's sheet is drawn in the shades of a palette beside it
 * ("battle.palette.png", its colour i the shade i's) or in its colours. */
#include "crossmod.h"

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "crossmod_onb.h"
#include "crossmod_parts.h"
#include "crossmod_traits.h"
#include "png_read.h"
#include "rom_file.h"

#define FILE_MOST (8u << 20)
#define FPS 60

/* the file `name` of the mod, a NUL past its end */
uint8_t *mod_file(const char *path, const char *name, size_t most, size_t *n) {
	if (!name[0] || strstr(name, "..")) return NULL;
	uint8_t *out = NULL;
	if (rom_file_zipped(path)) out = rom_file_member(path, name, most, n);
	else {
		char at[1400];
		snprintf(at, sizeof at, "%s/%s", path, name);
		FILE *f = fopen(at, "rb");
		long size = f && !fseek(f, 0, SEEK_END) ? ftell(f) : -1;
		if (size >= 0 && (size_t)size <= most && !fseek(f, 0, SEEK_SET) && (out = malloc((size_t)size + 1)) != NULL) {
			*n = fread(out, 1, (size_t)size, f);
			if (*n != (size_t)size) { free(out); out = NULL; }
		}
		if (f) fclose(f);
	}
	if (out) out[*n] = 0;
	return out;
}

uint8_t *mod_picture(const char *path, const char *name, int *w, int *h) {
	size_t n = 0;
	uint8_t *file = mod_file(path, name, FILE_MOST, &n), *px = file ? png_read(file, n, w, h) : NULL;
	free(file);
	return px;
}

/* the text between the quotes after `key` and an equals sign, or the word there without any, in a line from `line`; "" none */
static void quoted(const char *line, const char *key, char *out, size_t n) {
	size_t len = strlen(key);
	const char *end = line + strcspn(line, "\r\n");
	out[0] = 0;
	for (const char *p = line; (p = strstr(p, key)) != NULL && p < end; p += len) {
		if (p > line && !isspace((unsigned char)p[-1])) continue;
		const char *q = p + len;
		while (*q == ' ' || *q == '\t') ++q;
		if (*q != '=') continue;
		for (++q; *q == ' ' || *q == '\t';) ++q;
		size_t i = 0;
		if (*q != '"') {
			while (q < end && (isalnum((unsigned char)*q) || *q == '-' || *q == '.') && i + 1 < n) out[i++] = *q++;
			out[i] = 0;
			return;
		}
		for (++q; q < end && *q != '"' && i + 1 < n; ++q) out[i++] = *q;
		out[i] = 0;
		return;
	}
}

/* ... `key`'s, or the line's first in quotes (the newer animations' `animation "IDLE"`) */
static void named(const char *line, const char *key, char *out, size_t n) {
	quoted(line, key, out, n);
	const char *q = line + strcspn(line, "\"\r\n");
	if (!out[0] && *q == '"') snprintf(out, n, "%.*s", (int)strcspn(q + 1, "\"\r\n"), q + 1);
}

/* a field of the package's, by the line it begins */
static void field(const char *toml, const char *key, char *out, size_t n) {
	size_t len = strlen(key);
	out[0] = 0;
	for (const char *l = toml; l; l = strchr(l, '\n') ? strchr(l, '\n') + 1 : NULL)
		if (!strncmp(l, key, len) && (l[len] == ' ' || l[len] == '=')) { quoted(l, key, out, n); return; }
}

/* (one of OpenNetBattle's: what its script says for it) */
static char *script_package(const char *path) {
	size_t n = 0;
	char *lua = (char *)mod_file(path, "entry.lua", TEXT_MOST, &n), *toml = lua ? onb_package(lua) : NULL;
	free(lua);
	return toml;
}

static bool from_onb(const char *toml) {
	char engine[16];
	field(toml, "engine", engine, sizeof engine);
	return !strcmp(engine, ONB_ENGINE);
}

static char *package(const char *path) {
	size_t n = 0;
	char *toml = (char *)mod_file(path, "package.toml", TEXT_MOST, &n), kind[16];
	if (!toml) toml = script_package(path);
	if (!toml) return NULL;
	field(toml, "category", kind, sizeof kind);
	if (!strcmp(kind, "player")) return toml;
	free(toml);
	return NULL;
}

bool crossmod_there(const char *path) {
	char *toml = package(path);
	free(toml);
	return toml != NULL;
}

static void called(const char *toml, char *name, size_t n);

void crossmod_name_of(const char *path, char *name, size_t n) {
	char *toml = package(path);
	name[0] = 0;
	if (toml) called(toml, name, n);
	free(toml);
}

/* Whether the line `p` is in is the script's, and not a comment */
bool mod_live(const char *lua, const char *p) {
	while (p > lua && p[-1] != '\n') --p;
	return strncmp(p + strspn(p, " \t"), "--", 2) != 0;
}

/* the file in quotes at `p`, in its line, whose name ends in `ends`; false none */
bool mod_file_at(const char *p, const char *ends, char *out, size_t n) {
	const char *q = p + strcspn(p, "\"'\n");
	const size_t i = *q && *q != '\n' ? strcspn(q + 1, "\"'\n") : 0, e = strlen(ends);
	if (i <= e || i >= n || strncmp(q + 1 + i - e, ends, e)) return false;
	snprintf(out, n, "%.*s", (int)i, q + 1);
	return true;
}

/* The file the script gives him by `call` ("player:set_texture("), there or in a name of the script's set before it ("local base =
 * Resources.load_texture("x.png")"); false where it does not say. The first that is no comment */
static bool given(const char *lua, const char *call, const char *ends, char *out, size_t n) {
	for (const char *p = lua; p && (p = strstr(p, call)) != NULL;) {
		const char *at = p;
		char set[64];
		p += strlen(call);
		if (!mod_live(lua, at)) continue;
		if (mod_file_at(p, ends, out, n)) return true;
		const size_t len = strspn(p, "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789_");
		if (!len || len > 40 || p[len] != ')') continue;
		snprintf(set, sizeof set, "%.*s", (int)len, p);
		for (const char *q = lua; (q = strstr(q, set)) != NULL && q < at; q += len) {
			const char *v = q + len + strspn(q + len, " \t");
			if ((q == lua || isspace((unsigned char)q[-1])) && *v == '=' && mod_live(lua, q) && mod_file_at(v, ends, out, n)) return true;
		}
	}
	return false;
}

/* the battle files' name less its end, as the script loads them ("battle" where it does not say), and his sheet's */
static void stem_of(const char *path, char *stem, size_t n, char *sheet, size_t most) {
	size_t len = 0;
	char *lua = (char *)mod_file(path, "entry.lua", TEXT_MOST, &len), name[80];
	snprintf(stem, n, "battle");
	const bool said = lua && (given(lua, "player:load_animation(", ".animation", name, sizeof name) || given(lua, "load_animation(", ".animation", name, sizeof name));
	if (said && strlen(name) - 10 < n) snprintf(stem, n, "%.*s", (int)(strlen(name) - 10), name);
	snprintf(sheet, most, "%s.png", stem);
	if (lua && given(lua, "player:set_texture(", ".png", name, sizeof name) && strlen(name) < most) snprintf(sheet, most, "%s", name);
	free(lua);
}

/* ... and his sheet's, which OpenNetBattle's names by itself */
static void battle_of(const char *path, const char *toml, char *stem, size_t n, char *sheet, size_t most) {
	stem_of(path, stem, n, sheet, most);
	if (!from_onb(toml)) return;
	char name[80];
	field(toml, "battle_animation_path", name, sizeof name);
	char *end = strstr(name, ".animation");
	if (end) snprintf(stem, n, "%.*s", (int)(end - name), name);
	field(toml, "battle_texture_path", name, sizeof name);
	if (name[0]) snprintf(sheet, most, "%s", name);
}

static int number(const char *line, const char *key, int none) {
	char v[24];
	quoted(line, key, v, sizeof v);
	return v[0] ? atoi(v) : none;
}

/* "0.033" seconds or "2f" frames, one frame at least */
static uint16_t time_of(const char *line) {
	char v[24];
	quoted(line, "duration", v, sizeof v);
	double t = atof(v);
	int frames = strchr(v, 'f') ? (int)t : (int)(t * FPS + 0.5);
	return (uint16_t)(frames < 1 ? 1 : frames > 600 ? 600 : frames);
}

static void frame_of(Crossmod *m, const char *l) {
	CrossmodFrame f = { .time = time_of(l), .flip = number(l, "flipx", 0) != 0 };
	f.x = (int16_t)number(l, "x", 0);
	f.y = (int16_t)number(l, "y", 0);
	f.w = (int16_t)number(l, "w", 0);
	f.h = (int16_t)number(l, "h", 0);
	f.ox = (int16_t)number(l, "originx", 0);
	f.oy = (int16_t)number(l, "originy", 0);
	/* (one that runs past its sheet is cut there, as its own game draws it: DiVE's last step up-left by three columns) */
	if (f.x >= 0 && f.x < m->w && f.w > m->w - f.x) f.w = (int16_t)(m->w - f.x);
	if (f.y >= 0 && f.y < m->h && f.h > m->h - f.y) f.h = (int16_t)(m->h - f.y);
	bool in = f.w > 0 && f.h > 0 && f.x >= 0 && f.y >= 0 && f.x + f.w <= m->w && f.y + f.h <= m->h;
	if (!in) f.w = f.h = 0;   /* (a blank picture) */
	m->frames[m->nframes++] = f;
	++m->states[m->nstates - 1].n;
}

/* a point of the last picture's, by any case of its name: his buster's, his arm's end, where a blade begins, or a sword's hilt, with
 * which the arm that holds it comes */
static void point_of(Crossmod *m, const char *l) {
	char label[16];
	named(l, "label", label, sizeof label);
	for (char *c = label; *c; ++c) *c = (char)toupper((unsigned char)*c);
	if (!m->states[m->nstates - 1].n) return;
	CrossmodFrame *f = &m->frames[m->nframes - 1];
	if (!strcmp(label, "HILT")) {
		f->hilt = true;
		f->hx = (int16_t)number(l, "x", 0);
		f->hy = (int16_t)number(l, "y", 0);
	}
	if (!strcmp(label, "ENDPOINT")) {
		f->ex = (int16_t)number(l, "x", 0);
		f->ey = (int16_t)number(l, "y", 0);
		f->blade = true;
	}
	if (strcmp(label, "BUSTER")) return;
	f->bx = (int16_t)number(l, "x", 0);
	f->by = (int16_t)number(l, "y", 0);
	f->armed = true;
}

void mod_animation(Crossmod *m, const char *text) {
	for (const char *l = text; l; l = strchr(l, '\n') ? strchr(l, '\n') + 1 : NULL) {
		while (*l == ' ' || *l == '\t') ++l;
		if (!strncmp(l, "animation ", 10) && m->nstates < CROSSMOD_STATES) {
			CrossmodState *s = &m->states[m->nstates++];
			s->first = (uint16_t)m->nframes;
			named(l, "state", s->name, sizeof s->name);
		} else if ((!strncmp(l, "frame ", 6) || !strncmp(l, "blank ", 6)) && m->nstates && m->nframes < CROSSMOD_FRAMES) frame_of(m, l);
		else if (!strncmp(l, "point ", 6) && m->nstates) point_of(m, l);
	}
}

/* A swing's last pictures with a hilt to them have no arm drawn, which comes with the hilt in the mod's own game: his
 * last with one held for as long */
static void swings_armed(Crossmod *m) {
	for (int i = 0; i < m->nstates; ++i) {
		CrossmodState *s = &m->states[i];
		if (!strstr(s->name, "SWING_")) continue;
		while (s->n > 1 && m->frames[s->first + s->n - 1].hilt) {
			CrossmodFrame *last = &m->frames[s->first + --s->n];
			last[-1].time = (uint16_t)(last[-1].time + last->time);
		}
	}
}

const CrossmodState *crossmod_state(const Crossmod *m, const char *name) {
	static const char *const before[] = { "CHARACTER_", "PLAYER_", "" };
	for (size_t b = 0; b < sizeof before / sizeof *before; ++b)
		for (int i = 0; i < m->nstates; ++i) {
			const char *s = m->states[i].name;
			size_t len = strlen(before[b]);
			if (m->states[i].n && !strncmp(s, before[b], len) && !strcmp(s + len, name)) return &m->states[i];
		}
	return NULL;
}

const CrossmodState *crossmod_thing(const Crossmod *m, const char *name) {
	for (int i = 0; i < m->nstates; ++i) if (m->states[i].n && !strcmp(m->states[i].name, name)) return &m->states[i];
	return crossmod_state(m, name);
}

const CrossmodFrame *crossmod_arm(const Crossmod *m, const CrossmodFrame *f) {
	if (f->arm) return &m->frames[f->arm - 1];
	int at = (int)(f - m->frames), nth = 0;
	for (int i = 0; i < m->nstates; ++i)
		if (at >= m->states[i].first && at < m->states[i].first + m->states[i].n) nth = at - m->states[i].first;
	/* (picture for picture with his body's, the last held) */
	for (int i = 0; f->armed && i < m->nstates; ++i) {
		const CrossmodState *s = &m->states[i];
		if (s->n && !strcmp(s->name, "BUSTER")) return &m->frames[s->first + (nth < s->n ? nth : s->n - 1)];
	}
	return NULL;
}

const CrossmodFrame *crossmod_worn(const Crossmod *m, const CrossmodFrame *f) { return f->worn ? &m->frames[f->worn - 1] : NULL; }

/* MegaMan's own, in the mods made over his pictures: his head over his feet, his buster, his blade's last place */
#define HEAD_UP  38
#define ARM_UP   25
#define BLADE_X  (-5)
#define BLADE_UP 36
#define TALL     8   /* ... and a head this far over his is another stature */

static int8_t past(int v, int megamans) {
	int by = v - megamans;
	/* (a pixel is the mods' own rounding) */
	return (int8_t)(by >= -1 && by <= 1 ? 0 : by < -32 ? -32 : by > 32 ? 32 : by);
}

/* How high over his feet the hand he holds out in `f` is: the middle of
 * what reaches the furthest the way he faces */
static int hand_up(const Crossmod *m, const CrossmodFrame *f) {
	for (int c = 0; c < f->w; ++c) {
		const int x = f->flip ? c : f->w - 1 - c;
		int sum = 0, n = 0;
		for (int y = 0; y < f->h; ++y)
			if (m->sheet[4 * ((size_t)(f->y + y) * (size_t)m->w + (size_t)(f->x + x)) + 3] >= 128) { sum += y; ++n; }
		if (n) return f->oy - sum / n;
	}
	return ARM_UP;
}

CrossmodReach crossmod_reach(const Crossmod *m) {
	CrossmodReach r = { 0 };
	const CrossmodState *idle = crossmod_state(m, "IDLE"), *shoot = crossmod_state(m, "SHOOT"), *swing = crossmod_state(m, "SWING_HILT");
	const CrossmodFrame *f = idle ? &m->frames[idle->first] : NULL;
	for (int i = 0; f && i < f->w * f->h; ++i) {
		if (m->sheet[4 * ((size_t)(f->y + i / f->w) * (size_t)m->w + (size_t)(f->x + i % f->w)) + 3] < 128) continue;
		r.head = past(f->oy - i / f->w, HEAD_UP);
		break;
	}
	if (r.head < 0) r.head = 0;
	f = shoot ? &m->frames[shoot->first] : NULL;
	if (f && f->armed) r.arm = past(f->oy - f->by, ARM_UP);
	/* (a taller Navi whose mod marks no place for a gun: Serenade's) */
	else if (f && r.head >= TALL) r.arm = past(hand_up(m, &m->frames[shoot->first + (shoot->n > 1)]), ARM_UP);
	/* (a swing with no such point: as high as his arm is) */
	r.blade = r.arm;
	/* (one whose arm is where MegaMan's is stands as he does, and his points are for a blade of his own: Zero's, DiVE's) */
	for (int i = swing && r.arm ? swing->n : 0; i-- > 0;) {
		f = &m->frames[swing->first + i];
		if (!f->blade) continue;
		r.blade_x = past(f->ex - f->ox, BLADE_X);
		r.blade = past(f->oy - f->ey, BLADE_UP);
		break;
	}
	return r;
}

/* The pictures of `o` after his, its sheet under his own: the first's number, -1 with no room */
int mod_joined(Crossmod *m, const Crossmod *o) {
	const int w = m->w > o->w ? m->w : o->w, first = m->nframes;
	if (!o->sheet || first + o->nframes > CROSSMOD_FRAMES || m->h + o->h > INT16_MAX) return -1;
	uint8_t *sheet = calloc((size_t)w * (size_t)(m->h + o->h), 4);
	if (!sheet) return -1;
	for (int y = 0; y < m->h; ++y) memcpy(sheet + 4 * (size_t)y * (size_t)w, m->sheet + 4 * (size_t)y * (size_t)m->w, 4 * (size_t)m->w);
	for (int y = 0; y < o->h; ++y) memcpy(sheet + 4 * (size_t)(m->h + y) * (size_t)w, o->sheet + 4 * (size_t)y * (size_t)o->w, 4 * (size_t)o->w);
	for (int i = 0; i < o->nframes; ++i) {
		m->frames[first + i] = o->frames[i];
		m->frames[first + i].y = (int16_t)(o->frames[i].y + m->h);
	}
	m->nframes += o->nframes;
	free(m->sheet);
	m->sheet = sheet;
	m->w = w;
	m->h += o->h;
	return first;
}

/* ... worn over his: over each picture of a state of his the one its state of that name shows by then */
static bool wear(Crossmod *m, const Crossmod *o) {
	const int first = mod_joined(m, o);
	if (first < 0) return false;
	for (int i = 0; i < m->nstates; ++i) {
		const CrossmodState *s = &m->states[i], *t = NULL;
		for (int j = 0; j < o->nstates && !t; ++j)
			if (o->states[j].n && !strcmp(o->states[j].name, s->name)) t = &o->states[j];
		for (int k = 0, at = 0, j = 0, until = t ? o->frames[t->first].time : 0; t && k < s->n; at += m->frames[s->first + k++].time) {
			while (j + 1 < t->n && at >= until) until += o->frames[t->first + ++j].time;
			m->frames[s->first + k].worn = (uint16_t)(first + t->first + j + 1);
		}
	}
	return true;
}

/* What his script puts on him for good, a picture kept in step with his ("cape = player:create_sync_node()", then
 * "cape:animation():load("cape.animation")", its sheet of the same name): the first, for which a mod has files */
static void dressed(Crossmod *m, const char *path, const char *lua) {
	static const char made[] = " = player:create_sync_node()", loads[] = ":animation():load(\"", ends[] = ".animation";
	for (const char *p = lua; p && (p = strstr(p, made)) != NULL; p += sizeof made - 1) {
		const char *from = p;
		char call[96], name[80];
		size_t n = 0;
		while (from > lua && (isalnum((unsigned char)from[-1]) || from[-1] == '_')) --from;
		if (!mod_live(lua, p) || p - from > 48) continue;
		snprintf(call, sizeof call, "%.*s%s", (int)(p - from), from, loads);
		const char *file = strstr(p, call);
		if (!file || !mod_live(lua, file)) continue;
		file += strlen(call);
		size_t len = strcspn(file, "\"\n");
		if (len < sizeof ends || len >= sizeof name || strncmp(file + len - (sizeof ends - 1), ends, sizeof ends - 1)) continue;
		snprintf(name, sizeof name, "%.*s", (int)len, file);
		char *text = (char *)mod_file(path, name, TEXT_MOST, &n);
		snprintf(name, sizeof name, "%.*s.png", (int)(len - (sizeof ends - 1)), file);
		Crossmod *o = text ? calloc(1, sizeof *o) : NULL;
		if (o) o->sheet = mod_picture(path, name, &o->w, &o->h);
		if (o && o->sheet) mod_animation(o, text);
		bool worn = o && wear(m, o);
		crossmod_free(o);
		free(text);
		if (worn) return;
	}
}

/* a sheet of the mod's past his own and its states, NULL none */
static Crossmod *sheet_of(const char *path, const char *stem) {
	char png[80], anim[80], *text = NULL;
	Crossmod *o = calloc(1, sizeof *o);
	size_t n = 0;
	snprintf(png, sizeof png, "%s.png", stem);
	snprintf(anim, sizeof anim, "%s.animation", stem);
	if (o) o->sheet = mod_picture(path, png, &o->w, &o->h);
	if (o && o->sheet) text = (char *)mod_file(path, anim, TEXT_MOST, &n);
	if (text) mod_animation(o, text);
	free(text);
	if (o && !o->nframes) { crossmod_free(o); o = NULL; }
	return o;
}

/* ... its states by its file's name too ("vine:DEFAULT"), for what his script calls up */
static void beside(Crossmod *m, const char *path, const char *stem) {
	Crossmod *o = sheet_of(path, stem);
	const char *name = strrchr(stem, '/') ? strrchr(stem, '/') + 1 : stem;
	const int states = m->nstates, first = o && states + o->nstates <= CROSSMOD_STATES ? mod_joined(m, o) : -1;
	for (int i = 0; first >= 0 && i < o->nstates; ++i) {
		CrossmodState *s = &m->states[m->nstates++];
		*s = o->states[i];
		snprintf(s->name, sizeof s->name, "%.8s:%.20s", name, o->states[i].name);
		s->first = (uint16_t)(first + o->states[i].first);
	}
	crossmod_free(o);
}

/* What a mod has beside his own pictures: his shield's among his states, and the sparks of his charge */
static void more_of(Crossmod *m, const char *path) {
	Crossmod *ex = sheet_of(path, "EX_Skills");
	const int states = m->nstates, first = ex && states + ex->nstates <= CROSSMOD_STATES ? mod_joined(m, ex) : -1;
	for (int i = 0; first >= 0 && i < ex->nstates; ++i) {
		m->states[m->nstates] = ex->states[i];
		m->states[m->nstates++].first = (uint16_t)(first + ex->states[i].first);
	}
	crossmod_free(ex);
	m->charge = sheet_of(path, "charge");
	if (m->charge && crossmod_state(m->charge, "CHARGING") && crossmod_state(m->charge, "CHARGED")) return;
	crossmod_free(m->charge);
	m->charge = NULL;
}

/* the sheet's shades given the palette's colours, where the mod has one beside it or his script sets one */
static void coloured(Crossmod *m, const char *path, const char *stem, const char *lua) {
	char name[80];
	int w = 0, h = 0;
	if (!lua || !given(lua, "player:set_palette(", ".png", name, sizeof name)) snprintf(name, sizeof name, "%s.palette.png", stem);
	uint8_t *pal = mod_picture(path, name, &w, &h);
	for (size_t i = 0, n = (size_t)m->w * (size_t)m->h; pal && i < n; ++i) {
		uint8_t *p = m->sheet + 4 * i;
		if (p[3] && p[0] < w * h) memcpy(p, pal + 4 * p[0], 3);
	}
	free(pal);
}

/* a picture's state `state` alone, its first frame, where an animation beside it says where that is: a portrait's or an
 * emotion window's sheet has all of them (the latter's may be numbered, `number_in`: NULL where none is) */
static uint8_t *still(const char *path, const char *png, const char *anim, const char *state, int *w, int *h, bool *number_in) {
	uint8_t *px = mod_picture(path, png, w, h);
	size_t n = 0;
	char *text = px ? (char *)mod_file(path, anim, TEXT_MOST, &n) : NULL, name[32];
	bool in = false;
	for (const char *l = text; l; l = strchr(l, '\n') ? strchr(l, '\n') + 1 : NULL) {
		while (*l == ' ' || *l == '\t') ++l;
		if (!strncmp(l, "animation ", 10)) {
			named(l, "state", name, sizeof name);
			size_t len = strlen(state);
			in = !strncmp(name, state, len) && (!name[len] || (number_in && isdigit((unsigned char)name[len])));
			if (in && number_in) *number_in = name[len] != 0;
		} else if (in && !strncmp(l, "frame ", 6)) {
			int x = number(l, "x", 0), y = number(l, "y", 0), fw = number(l, "w", 0), fh = number(l, "h", 0);
			if (x < 0 || y < 0 || fw < 1 || fh < 1 || fw > *w - x || fh > *h - y) break;
			/* (upwards in place: a row is never written past where it is read) */
			for (int r = 0; r < fh; ++r) memmove(px + 4 * (size_t)r * (size_t)fw, px + 4 * ((size_t)(y + r) * (size_t)*w + (size_t)x), 4 * (size_t)fw);
			*w = fw;
			*h = fh;
			break;
		}
	}
	free(text);
	return px;
}

/* What it is called before "Cross": "DiVE Cross" and "BassCrossMegaMan" have the word already, in the short name or the long */
static void called(const char *toml, char *name, size_t n) {
	char s[96];
	for (int k = 0; k < 2; ++k) {
		field(toml, k ? "long_name" : "name", s, sizeof s);
		char *end = strstr(s, "Cross"), *from = s;
		if (!end || end == s) continue;
		*end = 0;
		if (strrchr(s, '(')) from = strrchr(s, '(') + 1;
		while (*from == ' ') ++from;
		while (end > from && (end[-1] == ' ' || end[-1] == '-')) *--end = 0;
		if (!*from) continue;
		snprintf(name, n, "%s", from);
		return;
	}
	field(toml, "name", s, sizeof s);
	/* (MegaMan himself, its long name says which) */
	if (!strcmp(s, "MegaMan")) field(toml, "long_name", s, sizeof s);
	snprintf(name, n, "%s", s);
	if (!name[0]) snprintf(name, n, "Custom");
}

/* (by its first letters: "Fire" and "fire" are written both) */
static uint8_t element_of(const char *toml) {
	static const char *const names[] = { [CROSSMOD_FIRE] = "fire", "aqua", "elec", "wood", "wind", "break" };
	char s[16];
	field(toml, "element", s, sizeof s);
	for (char *c = s; *c; ++c) *c = (char)tolower((unsigned char)*c);
	for (uint8_t i = CROSSMOD_FIRE; i <= CROSSMOD_BREAK; ++i) if (!strcmp(s, names[i])) return i;
	return CROSSMOD_NULL;
}

static CrossmodKind kind_of(const Crossmod *m) {
	for (int i = 0; i < m->nstates; ++i) {
		const char *s = m->states[i].name;
		if (m->states[i].n && (strstr(s, "SABER") || strstr(s, "SWORD") || strstr(s, "SLASH"))) return CROSSMOD_SWORD;
	}
	return CROSSMOD_BUSTER;
}

Crossmod *crossmod_read(const char *path) {
	char *toml = package(path), stem[64], name[80], from[80];
	Crossmod *m = toml ? calloc(1, sizeof *m) : NULL;
	if (m) {
		size_t n = 0;
		called(toml, m->name, sizeof m->name);
		m->element = element_of(toml);
		battle_of(path, toml, stem, sizeof stem, name, sizeof name);
		m->sheet = mod_picture(path, name, &m->w, &m->h);
		snprintf(name, sizeof name, "%s.png", stem);
		if (!m->sheet) m->sheet = mod_picture(path, name, &m->w, &m->h);
		char *lua = (char *)mod_file(path, "entry.lua", TEXT_MOST, &n);
		if (m->sheet) coloured(m, path, stem, lua);
		snprintf(name, sizeof name, "%s.animation", stem);
		char *text = m->sheet ? (char *)mod_file(path, name, TEXT_MOST, &n) : NULL;
		if (text) mod_animation(m, text);
		if (from_onb(toml)) onb_states(m);
		else swings_held(m);
		free(text);
		if (m->nframes) dressed(m, path, lua);
		swings_armed(m);
		if (m->nframes) more_of(m, path);
		static const struct { const char *word, *stem; } called_up[] = { { "\"vine.png\"", "vine" }, { "create_thorn(", "thorn" }, { "make_icespike(", "attacks/ice/ice" } };
		for (size_t i = 0; m->nframes && lua && i < sizeof called_up / sizeof *called_up; ++i) if (strstr(lua, called_up[i].word)) beside(m, path, called_up[i].stem);
		field(toml, "mugshot_texture_path", from, sizeof from);
		field(toml, "mugshot_animation_path", name, sizeof name);
		m->mug = still(path, from, name, "IDLE", &m->mug_w, &m->mug_h, NULL);
		/* (some name theirs in the script alone) */
		field(toml, "emotions_texture_path", from, sizeof from);
		field(toml, "emotions_animation_path", name, sizeof name);
		m->emotions = still(path, from[0] ? from : "emotions.png", name[0] ? name : "emotions.animation", "DEFAULT", &m->emotions_w, &m->emotions_h, &m->emotions_count);
		m->kind = kind_of(m);
		crossmod_moves(m, lua);
		free(lua);
		if (!m->sheet || !crossmod_state(m, "IDLE")) { crossmod_free(m); m = NULL; }
	}
	free(toml);
	return m;
}

Crossmod *crossmod_part(const char *path, CrossmodPart part) {
	static const struct { const char *png, *anim, *png_else, *anim_else; } parts[] = {
		[CROSSMOD_WALK] = { "overworld_texture_path", "overworld_animation_path", "overworld.png", "overworld.animation" },
		[CROSSMOD_TALK] = { "mugshot_texture_path", "mugshot_animation_path", "mug.png", "mug.animation" },
		[CROSSMOD_MOODS] = { "emotions_texture_path", "emotions_animation_path", "emotions.png", "emotions.animation" },
	};
	char *toml = package(path), png[80], anim[80], *text = NULL;
	Crossmod *m = toml ? calloc(1, sizeof *m) : NULL;
	size_t n = 0;
	if (m) {
		field(toml, parts[part].png, png, sizeof png);
		field(toml, parts[part].anim, anim, sizeof anim);
		m->sheet = mod_picture(path, png[0] ? png : parts[part].png_else, &m->w, &m->h);
		if (m->sheet) text = (char *)mod_file(path, anim[0] ? anim : parts[part].anim_else, TEXT_MOST, &n);
		char moods[ONB_MOODS_TEXT];
		if (m->sheet && !text && part == CROSSMOD_MOODS && from_onb(toml)) {
			onb_moods(m->w, m->h, moods);
			mod_animation(m, moods);
		}
		if (text) mod_animation(m, text);
		if (!m->nframes) { crossmod_free(m); m = NULL; }
	}
	free(text);
	free(toml);
	return m;
}

bool crossmod_traits(const char *path, CrossmodTraits *t) {
	char *toml = package(path);
	size_t n = 0;
	char *lua = toml ? (char *)mod_file(path, "entry.lua", TEXT_MOST, &n) : NULL;
	crossmod_traits_of(toml, lua, t);
	free(lua);
	free(toml);
	return toml != NULL;
}

void crossmod_free(Crossmod *m) {
	if (!m) return;
	crossmod_free(m->charge);
	free(m->sheet);
	free(m->mug);
	free(m->emotions);
	free(m);
}
