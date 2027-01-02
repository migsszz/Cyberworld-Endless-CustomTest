/* Options' Mods page (options_state.h), opened from the title's Game page
 * under Add-ons: the folder of the player's own characters (crossmod.h), and
 * each found there or among the ROMs, with a page of its own for what it
 * is: one of MegaMan's Crosses, a character to play as, a foe to meet, each
 * on or off (cross_choice.h). The Crosses go into the ROM's copy
 * as the core starts, so a change after that plays from the next start on,
 * and the box says so; a character is a run's own, chosen in its setup (docs/game/meta/custom-crosses.md). */
#include "options_state.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "audio.h"
#include "cross_choice.h"
#include "crossmod.h"
#include "custom_cross.h"
#include "custom_hero.h"
#include "game.h"
#include "options_text.h"

typedef struct { char file[256], name[CROSSMOD_NAME + 1]; bool gone, encounter; } Character;
static Character there[CROSSES_SHOWN];
static int nthere, open_at;
enum { TAB_CHARACTERS, TAB_ENCOUNTERS };
static int tab;
static bool choosing;      /* (the folder's chooser is open) */
static int said;           /* (what it came to, an OptionsWord, till the page is opened again; 0 none) */

bool options_cross_here(void) { return custom_cross_here(); }

static bool listed(const char *file) {
	for (int i = 0; i < nthere; ++i)
		if (!strcmp(there[i].file, file)) return true;
	return false;
}

/* (`user` whether it is the encounters' turn) */
static bool take(const char *path, void *user) {
	const char *s = strrchr(path, '/');
	Character *c = &there[nthere];
	s = s ? s + 1 : path;
	/* (one of a name alone: the choice keeps the name) */
	if (listed(s) || strlen(s) >= sizeof c->file) return false;
	*c = (Character){ .encounter = user != NULL };
	snprintf(c->file, sizeof c->file, "%s", s);
	(user ? crossmod_foe_name : crossmod_name_of)(path, c->name, sizeof c->name);
	return ++nthere == CROSSES_SHOWN;
}

/* (each tab's together) */
static int by_name(const void *a, const void *b) {
	const Character *x = a, *y = b;
	return x->encounter != y->encounter ? x->encounter - y->encounter : strcmp(x->name, y->name);
}

/* the tab's first, how many it has, and how many of them are there */
static int first_of(int t) {
	int n = 0;
	for (int i = 0; t == TAB_ENCOUNTERS && i < nthere; ++i) n += !there[i].encounter;
	return n;
}
static int many_of(int t) { return t == TAB_ENCOUNTERS ? nthere - first_of(t) : first_of(TAB_ENCOUNTERS); }
static int found(int t) {
	int n = 0;
	for (int i = first_of(t), end = i + many_of(t); i < end; ++i) n += !there[i].gone;
	return n;
}

/* (one that is on and gone, to be turned off: an encounter where it is neither Cross nor character, for its file is not there to say) */
static void gone(const char *file) {
	if (!file[0] || listed(file) || nthere == CROSSES_SHOWN) return;
	Character *c = &there[nthere++];
	*c = (Character){ .gone = true, .encounter = !cross_choice_is(file, CROSS_ROLE_CROSS) && !cross_choice_is(file, CROSS_ROLE_CHARACTER) };
	snprintf(c->file, sizeof c->file, "%s", file);
	snprintf(c->name, sizeof c->name, "%.12s", file);
}

void options_cross_look(void) {
	const CrossChoice *c = cross_choice();
	nthere = said = 0;
	custom_cross_each(take, NULL);
	if (nthere < CROSSES_SHOWN) custom_cross_foes(take, &nthere);
	for (int k = 0; k < CROSS_CHOICES; ++k) gone(c->file[k]);
	for (int k = 0; k < CHARACTER_CHOICES; ++k) { gone(c->character[k]); gone(c->enemy[k]); gone(c->buddy[k]); }
	qsort(there, (size_t)nthere, sizeof *there, by_name);
}

static const Character *of(int kind) { return &there[first_of(tab) + kind - LINE_CROSS_WHO]; }
/* (the character whose own page is shown, and what a line of it says he is) */
static const Character *whose(int kind) { return kind < LINE_CROSS_FILES ? &there[open_at] : of(kind); }
static CrossRole role_of(int kind) { return (CrossRole)(kind - LINE_ROLE); }
static bool is(int kind, CrossRole role) { return cross_choice_is(whose(kind)->file, role); }

/* the Crosses' places taken, of their five */
static int taken(void) {
	int n = 0;
	for (int k = 0; k < CROSS_CHOICES; ++k) n += cross_choice()->file[k][0] != 0;
	return n;
}

const char *options_cross_title(void) { return there[open_at].name; }

int options_cross_tab(void) { return tab; }
void options_cross_turn_tab(void) { tab = !tab; }

const char *const *options_cross_tabs(void) {
	static const char *words[OPTIONS_CROSS_TABS];
	words[TAB_CHARACTERS] = options_word(OW_TAB_CHARACTERS);
	words[TAB_ENCOUNTERS] = options_word(OW_TAB_ENCOUNTERS);
	return words;
}

int options_cross_lines(int *kinds) {
	int n = 0;
	kinds[n++] = LINE_CROSS_FILES;
	for (int i = 0, all = many_of(tab); i < all; ++i) kinds[n++] = LINE_CROSS_WHO + i;
	return n;
}

/* (an encounter neither a Cross nor one to play as) */
int options_role_lines(int *kinds) {
	int n = 0;
	for (int r = there[open_at].encounter ? CROSS_ROLE_ENEMY : CROSS_ROLE_CROSS; r < CROSS_ROLES; ++r) kinds[n++] = LINE_ROLE + r;
	return n;
}

void options_cross_open(int kind) { open_at = first_of(tab) + kind - LINE_CROSS_WHO; }

/* (what one is, short where it is more than one: they share a row with its name) */
static const char *roles_word(int kind) {
	static const OptionsWord words[CROSS_ROLES] = { OW_ROLE_CROSS, OW_ROLE_CHARACTER, OW_ROLE_ENEMY, OW_ROLE_BUDDY };
	static char s[32];
	int n = 0, at = 0;
	for (int r = 0; r < CROSS_ROLES; ++r) n += is(kind, (CrossRole)r);
	if (!n) return options_word(OW_OFF);
	/* (three do not fit beside a name) */
	if (n > 2) { snprintf(s, sizeof s, "%d %s", n, options_word(OW_ON)); return s; }
	for (int r = 0; r < CROSS_ROLES; ++r)
		if (is(kind, (CrossRole)r)) at += snprintf(s + at, sizeof s - (size_t)at, "%s%s", at ? " " : "", options_word(n > 1 && r == CROSS_ROLE_CHARACTER ? OW_ROLE_PLAY : words[r]));
	return s;
}

const char *options_cross_value(int kind) {
	static char s[24];
	if (kind == LINE_CROSS_FILES) {
		snprintf(s, sizeof s, "%d %s", found(tab), options_word(OW_PATCHES_FOUND));
		return s;
	}
	if (kind < LINE_CROSS_FILES) return options_word(is(kind, role_of(kind)) ? OW_ON : OW_OFF);
	return whose(kind)->gone ? options_word(OW_PATCHES_MISSING) : roles_word(kind);
}

bool options_cross_turn(int kind) {
	const bool on = !is(kind, role_of(kind));
	if (kind >= LINE_CROSS_FILES || (on && whose(kind)->gone) || !cross_choice_make(whose(kind)->file, role_of(kind), on)) return false;
	custom_cross_ready();
	custom_hero_look();
	return true;
}

/* (a Cross alone waits for the next start) */
const char *options_cross_label(int kind) {
	const bool cross = kind == LINE_ROLE + CROSS_ROLE_CROSS || (kind >= LINE_CROSS_WHO && !is(kind, CROSS_ROLE_CHARACTER) && !is(kind, CROSS_ROLE_ENEMY) && !is(kind, CROSS_ROLE_BUDDY));
	return cross && custom_cross_waits(whose(kind)->file) ? options_word(OW_NEXT_START) : NULL;
}

/* ---- the folder ---- */

bool options_cross_choose(void) {
	said = 0;
	return choosing = launcher_cross_open();
}

static bool used(const char *file) { return cross_choice_is(file, CROSS_ROLE_CROSS) || cross_choice_is(file, CROSS_ROLE_CHARACTER) || cross_choice_is(file, CROSS_ROLE_ENEMY) || cross_choice_is(file, CROSS_ROLE_BUDDY); }

bool options_cross_choosing(void) {
	static char before[CROSSES_SHOWN][256];
	char dir[1024] = "";
	if (!choosing) return false;
	int end = launcher_cross_done(dir, sizeof dir);
	if (end == PATCHES_OPEN) return true;
	choosing = false;
	if (end == PATCHES_CANCELLED) return true;
	int had = nthere;
	for (int i = 0; i < had; ++i) memcpy(before[i], there[i].file, sizeof before[i]);
	/* (a phone's were copied in among the ROMs: no folder of its own) */
	if (dir[0]) cross_choice_folder(dir);
	options_cross_look();
	/* (those the folder brought are Crosses at once, as many as there is room for, and characters to play past them; an encounter a foe) */
	for (int i = 0; i < nthere; ++i) {
		bool new = !there[i].gone;
		for (int k = 0; k < had; ++k) new &= strcmp(before[k], there[i].file) != 0;
		if (new && !used(there[i].file) && there[i].encounter) cross_choice_make(there[i].file, CROSS_ROLE_ENEMY, true);
		else if (new && !used(there[i].file) && !cross_choice_make(there[i].file, CROSS_ROLE_CROSS, true)) cross_choice_make(there[i].file, CROSS_ROLE_CHARACTER, true);
	}
	custom_cross_ready();
	if (!found(TAB_CHARACTERS) && !found(TAB_ENCOUNTERS)) end = PATCHES_LOST;
	/* (the tab with something in it) */
	if (!found(tab) && found(!tab)) tab = !tab;
	said = end == PATCHES_LOST ? OW_CROSS_LOST : OW_CROSS_ADDED;
	audio_sfx(end == PATCHES_LOST ? SFX_ERROR : SFX_CONFIRM);
	return true;   /* (the dialog's confirming key on this frame is not the page's) */
}

const char *options_cross_note(int kind) {
	if (kind == LINE_CROSS_FILES) return options_word(choosing ? OW_CROSS_OPEN : said ? (OptionsWord)said : launcher_cross_can() ? OW_CROSS_PICK : OW_CROSS_PUT);
	if (whose(kind)->gone) return options_word(OW_CROSS_GONE_NOTE);
	if (kind >= LINE_CROSS_WHO) return options_word(whose(kind)->encounter ? OW_ENCOUNTER_NOTE : OW_MOD_NOTE);
	if (role_of(kind) == CROSS_ROLE_BUDDY) return options_word(is(kind, CROSS_ROLE_BUDDY) ? OW_BUDDY_ON_NOTE : OW_BUDDY_OFF_NOTE);
	if (role_of(kind) == CROSS_ROLE_ENEMY) return options_word(is(kind, CROSS_ROLE_ENEMY) ? OW_ENEMY_ON_NOTE : OW_ENEMY_OFF_NOTE);
	if (role_of(kind) == CROSS_ROLE_CHARACTER) return options_word(custom_hero_failed(whose(kind)->file) ? OW_CHARACTER_FAILED_NOTE : is(kind, CROSS_ROLE_CHARACTER) ? OW_CHARACTER_NOTE : OW_CHARACTER_OFF_NOTE);
	if (custom_cross_failed(whose(kind)->file)) return options_word(OW_CROSS_FAILED_NOTE);
	return options_word(is(kind, CROSS_ROLE_CROSS) ? OW_CROSS_ON_NOTE : taken() == CROSS_CHOICES ? OW_CROSS_FULL_NOTE : OW_CROSS_OFF_NOTE);
}

const char *options_cross_name(int kind) {
	static const OptionsWord names[CROSS_ROLES] = { OW_ROLE_CROSS, OW_ROLE_CHARACTER, OW_ROLE_ENEMY, OW_ROLE_BUDDY };
	static char s[24];
	/* (the Crosses' places taken, of their five) */
	if (kind == LINE_ROLE + CROSS_ROLE_CROSS) { snprintf(s, sizeof s, "%s %d/%d", options_word(OW_ROLE_CROSS), taken(), CROSS_CHOICES); return s; }
	if (kind < LINE_CROSS_FILES) return options_word(names[role_of(kind)]);
	return kind == LINE_CROSS_FILES ? options_word(OW_CROSS_FILES) : whose(kind)->name;
}

const char *options_cross_word(int kind) {
	static const char *const roles[CROSS_ROLES] = { "modcross", "modcharacter", "modenemy", "modbuddy" };
	return kind < LINE_CROSS_FILES ? roles[role_of(kind)] : kind == LINE_CROSS_FILES ? "modfolder" : "mod";
}
