/* custom_hero.h */
#include "custom_hero.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "bn6_look.h"
#include "cross_choice.h"
#include "crossmod.h"
#include "crossmod_install.h"
#include "custom_cross.h"
#include "emu.h"
#include "rom.h"
#include "text.h"

typedef struct { char path[1400], name[CROSSMOD_NAME + 1]; const char *strong, *held; CrossmodTraits traits; bool dives; } Hero;
#define HEROES (2 * CHARACTER_CHOICES)
static Hero *heroes;   /* (room for HEROES, where a build has them at all: those who dive, then those who are foes alone) */
static int nheroes, ndive;
static bool looked;
static char failed[256];   /* (the file of the last who could not) */
static char worn[CROSSMOD_NAME + 1];
static bool fighting;      /* (another is in his place, for a battle) */

static const char *file_of(const char *path) {
	const char *s = strrchr(path, '/');
	return s ? s + 1 : path;
}

/* a file's number: its name's, FNV's 32 bits, never one of the games' own Navis' (run_hero.h) */
static uint32_t id_of(const char *path) {
	uint32_t h = 2166136261u;
	for (const char *s = file_of(path); *s; ++s) h = (h ^ (uint8_t)*s) * 16777619u;
	return h < CUSTOM_HERO_IDS ? h + CUSTOM_HERO_IDS : h;
}

static bool take(const char *path, void *user) {
	(void)user;
	const bool dives = cross_choice_is(file_of(path), CROSS_ROLE_CHARACTER);
	if ((!dives && !cross_choice_is(file_of(path), CROSS_ROLE_ENEMY)) || custom_hero_at(id_of(path)) >= 0 || strlen(path) >= sizeof heroes[0].path) return false;
	Hero *h = &heroes[nheroes++];
	snprintf(h->path, sizeof h->path, "%s", path);
	crossmod_name_of(path, h->name, sizeof h->name);
	h->strong = NULL;
	h->dives = dives;
	ndive += dives;
	return nheroes == HEROES;
}

static int by_name(const void *a, const void *b) {
	const Hero *l = a, *r = b;
	return l->dives != r->dives ? r->dives - l->dives : strcmp(l->name, r->name);
}

void custom_hero_look(void) {
	looked = true;
	nheroes = ndive = 0;
	if (!custom_cross_here() || (!heroes && !(heroes = calloc(HEROES, sizeof *heroes)))) return;
	custom_cross_each(take, NULL);
	qsort(heroes, (size_t)nheroes, sizeof *heroes, by_name);
}

int custom_hero_count(void) {
	if (!looked) custom_hero_look();
	return ndive;
}

int custom_hero_foes(uint32_t id[CUSTOM_FOES]) {
	int n = 0;
	(void)custom_hero_count();
	for (int k = 0; k < nheroes && n < CUSTOM_FOES; ++k)
		if (cross_choice_is(file_of(heroes[k].path), CROSS_ROLE_ENEMY)) id[n++] = id_of(heroes[k].path);
	return n;
}

uint32_t custom_hero_id(int k) { return k >= 0 && k < custom_hero_count() ? id_of(heroes[k].path) : 0; }

int custom_hero_at(uint32_t id) {
	for (int k = 0; id && k < nheroes; ++k)
		if (id_of(heroes[k].path) == id) return k;
	return -1;
}

const char *custom_hero_file(int k) { return k >= 0 && k < nheroes ? heroes[k].path : ""; }

const char *custom_hero_name(int k) { return k >= 0 && k < nheroes ? heroes[k].name : ""; }

const char *custom_hero_strong(int k) {
	if (k < 0 || k >= nheroes) return "";
	if (!heroes[k].strong) {
		Crossmod *m = crossmod_read(heroes[k].path);
		/* (what he has in his Cross beside his charge, MegaMan's place has not) */
		heroes[k].strong = !m ? "" : m->charged == CROSSMOD_SLASH ? "Saber slash" : m->charged == CROSSMOD_SHOT ? "Buster shot" : custom_cross_strong(m);
		heroes[k].held = !m || !m->chips ? "" : m->chips == CROSSMOD_HELD_ROLLING ? "Hold A, no-element attack chips: Hell's Rolling" : "Hold A, no-element or Sword attack chips";
		crossmod_free(m);
		crossmod_traits(heroes[k].path, &heroes[k].traits);
	}
	return heroes[k].strong;
}

const CrossmodTraits *custom_hero_traits(int k) { return custom_hero_strong(k)[0] && crossmod_traits_any(&heroes[k].traits) ? &heroes[k].traits : NULL; }

const char *custom_hero_held(int k) { return custom_hero_strong(k)[0] ? heroes[k].held : ""; }

int custom_hero_last(void) {
	const char *last = cross_choice()->last;
	const int at = last[0] ? custom_hero_at(id_of(last)) : -1;
	return at < ndive ? at : -1;
}

void custom_hero_dived(int k) { cross_choice_dived(k >= 0 && k < nheroes ? file_of(heroes[k].path) : ""); }

/* ---- on the core ---- */

typedef struct { uint32_t id; char path[1400]; } Sought;

static bool seek(const char *path, void *user) {
	Sought *s = user;
	if (id_of(path) != s->id) return false;
	snprintf(s->path, sizeof s->path, "%s", path);
	return true;
}

bool custom_hero_path(uint32_t id, char *path, size_t n) {
	static Sought s;
	s = (Sought){ .id = id };
	bool there = id && custom_cross_here() && custom_cross_each(seek, &s);
	snprintf(path, n, "%s", s.path);
	return there;
}

bool custom_hero_field(const char *path, size_t most, CrossmodSprite *out) {
	Crossmod *m = crossmod_part(path, CROSSMOD_WALK);
	uint32_t base = custom_cross_base(BN6_LOOK_FIELD_WORD);
	bool ok = m && base && crossmod_field(m, R.data + base, ROM_SIZE - base, most, out);
	crossmod_free(m);
	return ok;
}

bool custom_hero_mug(const char *path, CrossmodSprite *out) {
	Crossmod *m = crossmod_part(path, CROSSMOD_TALK);
	bool ok = m && crossmod_mug(m, CROSSMOD_HERO_MUG, out);
	crossmod_free(m);
	return ok;
}

/* his emotion window by mood, as he is where the mod has none of it */
static void moods_of(const char *path, CrossmodHero *h) {
	static const char *const states[CROSSMOD_MOODS_SHOWN] = { "DEFAULT", "ANGER", "ANXIOUS", "SYNCHRO", "EVIL" };
	static uint8_t tiles[CROSSMOD_MOODS_SHOWN][CROSSMOD_FACE_BYTES], pals[CROSSMOD_MOODS_SHOWN][0x20];
	Crossmod *m = crossmod_part(path, CROSSMOD_MOODS);
	for (int i = 0; m && i < CROSSMOD_MOODS_SHOWN; ++i) {
		int at = crossmod_mood(m, states[i], tiles[i], pals[i]) ? i : h->faces[0] ? 0 : -1;
		if (at < 0) continue;
		h->faces[i] = tiles[at];
		h->pals[i] = pals[at];
	}
	crossmod_free(m);
}

/* his name for BN6's own lines: without its MegaMan where it is too long for them, then as much as they hold */
int custom_hero_called(const char *name, uint8_t out[CROSSMOD_CALLED]) {
	char s[24];
	size_t kin = sizeof "MegaMan" - 1, n = (size_t)snprintf(s, sizeof s, "%s", name);
	if (n >= sizeof s) n = sizeof s - 1;
	if (n > CROSSMOD_CALLED && n > kin && !strcmp(s + n - kin, "MegaMan")) n -= kin;
	s[n > CROSSMOD_CALLED ? CROSSMOD_CALLED : n] = 0;
	return ta_encode(s, out, CROSSMOD_CALLED);
}

/* (`battle`: for one, as an ally) */
static bool wear(const char *path, bool battle) {
	Crossmod *m = crossmod_read(path);
	uint32_t base = custom_cross_base(rom_u32(R.layout->sprite_lists));
	CrossmodSprite body = { 0 }, field = { 0 }, mug = { 0 };
	bool ok = m && base && crossmod_sprite(m, R.data + base, ROM_SIZE - base, CROSSMOD_HERO_BATTLE, &body);
	if (ok) {
		CrossmodHero h = { .put = custom_cross_put(m, &body), .battle = battle };
		CrossEffects effects;
		custom_cross_effects(m, &effects, &h.put);
		if (!battle && custom_hero_field(path, CROSSMOD_HERO_FIELD, &field)) h.field = &field;
		if (!battle && custom_hero_mug(path, &mug)) h.mug = &mug;
		moods_of(path, &h);
		h.letters = custom_hero_called(m->name, h.name);
		ok = crossmod_hero(&h);
		custom_cross_effects_free(&effects);
		if (ok && !battle) snprintf(worn, sizeof worn, "%s", m->name);
		printf("character: %s %s (%d, %d and %d bytes)\n", m->name, !ok ? "NOT put in" : battle ? "fights" : "dives", (int)body.size, (int)field.size, (int)mug.size);
	}
	free(body.data);
	free(field.data);
	free(mug.data);
	crossmod_free(m);
	return ok;
}

void custom_hero_wear(uint32_t id) {
	static uint32_t now;
	static char path[1400];
	if ((id == now && !fighting) || !custom_cross_here()) return;
	now = id;
	fighting = false;
	worn[0] = 0;
	if (!id) { crossmod_hero(NULL); return; }
	if (custom_hero_path(id, path, sizeof path) && wear(path, false)) return;
	snprintf(failed, sizeof failed, "%.255s", file_of(path));
	fprintf(stderr, "character: %s: MegaMan dives\n", path[0] ? "could not be drawn as BN6 draws MegaMan" : "his file is gone");
	crossmod_hero_gone();
}

bool custom_hero_fight(uint32_t id) {
	static char path[1400];
	if (!custom_hero_path(id, path, sizeof path)) return false;
	/* (one refused leaves MegaMan, whoever dived) */
	fighting = true;
	return wear(path, true);
}

bool custom_hero_rival(uint32_t id, HeroRival *out) {
	static char path[1400], called[CROSSMOD_NAME + 1];
	crossmod_rival(NULL);
	if (!id || !custom_hero_path(id, path, sizeof path)) return false;
	Crossmod *m = crossmod_read(path);
	const uint32_t base = custom_cross_base(rom_u32(R.layout->sprite_lists));
	CrossmodSprite body = { 0 };
	bool ok = m && base && crossmod_sprite(m, R.data + base, ROM_SIZE - base, CROSSMOD_MATE_ROOM, &body);
	if (ok) {
		CrossmodPut put = custom_cross_put(m, &body);
		CrossEffects effects;
		custom_cross_effects(m, &effects, &put);
		ok = crossmod_rival(&put);
		custom_cross_effects_free(&effects);
		*out = (HeroRival){ .charged = put.charged, .held = put.chips, .element = m->element, .name = called };
		if (!crossmod_traits(path, &out->traits)) memset(&out->traits, 0, sizeof out->traits);
		snprintf(called, sizeof called, "%s", m->name);
	}
	printf("character: %s %s (%d bytes)\n", m ? m->name : path, ok ? "is the opponent" : "cannot be an opponent", (int)body.size);
	free(body.data);
	crossmod_free(m);
	return ok;
}

bool custom_hero_body(const CrossmodBody *b, uint32_t form) {
	fighting = true;
	return custom_cross_here() && crossmod_body(b, form);
}

bool custom_hero_dive(const CrossmodBody *b, uint32_t form, const char *name) {
	const bool ok = custom_hero_body(b, form);
	snprintf(worn, sizeof worn, "%s", ok ? name : "");
	return ok;
}

const char *custom_hero_worn(void) { return worn[0] ? worn : NULL; }

void custom_hero_describe(FILE *f) {
	if (worn[0]) fprintf(f, "diver %s\n", worn);
}

bool custom_hero_failed(const char *file) { return failed[0] && !strcmp(failed, file); }
