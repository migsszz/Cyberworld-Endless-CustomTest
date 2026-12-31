/* The custom Crosses' lines of Options' Add-ons page (options_state.h): the
 * folder of the player's own characters (crossmod.h), and each found there
 * or among the ROMs, a Cross or not. They go into the ROM's copy as the
 * core starts, so a change after that plays from the next start on, and
 * the box says so (docs/game/meta/custom-crosses.md). */
#include "options_state.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "audio.h"
#include "cross_choice.h"
#include "crossmod.h"
#include "custom_cross.h"
#include "game.h"
#include "options_text.h"

typedef struct { char file[256], name[CROSSMOD_NAME + 1]; bool gone; } Character;
static Character there[CROSSES_SHOWN];
static int nthere, ngone;
static bool choosing;      /* (the folder's chooser is open) */
static int said;           /* (what it came to, an OptionsWord, till the page is opened again; 0 none) */

bool options_cross_here(void) { return custom_cross_here(); }

static bool listed(const char *file) {
	for (int i = 0; i < nthere; ++i)
		if (!strcmp(there[i].file, file)) return true;
	return false;
}

static bool take(const char *path, void *user) {
	(void)user;
	const char *s = strrchr(path, '/');
	Character *c = &there[nthere];
	s = s ? s + 1 : path;
	/* (one of a name alone: the choice keeps the name) */
	if (listed(s) || strlen(s) >= sizeof c->file) return false;
	*c = (Character){ .gone = false };
	snprintf(c->file, sizeof c->file, "%s", s);
	crossmod_name_of(path, c->name, sizeof c->name);
	return ++nthere == CROSSES_SHOWN;
}

static int by_name(const void *a, const void *b) { return strcmp(((const Character *)a)->name, ((const Character *)b)->name); }

void options_cross_look(void) {
	nthere = ngone = said = 0;
	custom_cross_each(take, NULL);
	qsort(there, (size_t)nthere, sizeof *there, by_name);
	/* (those that are on and gone, to be turned off) */
	for (int k = 0; k < CROSS_CHOICES; ++k) {
		const char *file = cross_choice()->file[k];
		if (!file[0] || listed(file) || nthere == CROSSES_SHOWN) continue;
		Character *c = &there[nthere++];
		*c = (Character){ .gone = true };
		snprintf(c->file, sizeof c->file, "%s", file);
		snprintf(c->name, sizeof c->name, "%.12s", file);
		++ngone;
	}
}

static const Character *of(int kind) { return &there[kind - LINE_CROSS_WHO]; }
static bool is_on(int kind) { return cross_choice_at(of(kind)->file) >= 0; }

int options_cross_lines(int *kinds) {
	int n = 0;
	kinds[n++] = LINE_CROSS_FILES;
	for (int i = 0; i < nthere; ++i) kinds[n++] = LINE_CROSS_WHO + i;
	return n;
}

const char *options_cross_value(int kind) {
	static char s[24];
	if (kind == LINE_CROSS_FILES) {
		snprintf(s, sizeof s, "%d %s", nthere - ngone, options_word(OW_PATCHES_FOUND));
		return s;
	}
	return options_word(of(kind)->gone ? OW_PATCHES_MISSING : is_on(kind) ? OW_ON : OW_OFF);
}

bool options_cross_turn(int kind, int dir) {
	(void)dir;
	if (kind == LINE_CROSS_FILES || !cross_choice_turn(of(kind)->file, !is_on(kind))) return false;
	custom_cross_ready();
	if (of(kind)->gone) options_cross_look();
	return true;
}

const char *options_cross_label(int kind) { return kind != LINE_CROSS_FILES && custom_cross_waits(of(kind)->file) ? options_word(OW_NEXT_START) : NULL; }

/* ---- the folder ---- */

bool options_cross_choose(void) {
	said = 0;
	return choosing = launcher_cross_open();
}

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
	/* (those the folder brought are on at once, as many as there is room for) */
	for (int i = 0; i < nthere; ++i) {
		bool new = !there[i].gone;
		for (int k = 0; k < had; ++k) new &= strcmp(before[k], there[i].file) != 0;
		if (new) cross_choice_turn(there[i].file, true);
	}
	custom_cross_ready();
	if (nthere == ngone) end = PATCHES_LOST;
	said = end == PATCHES_LOST ? OW_CROSS_LOST : OW_CROSS_ADDED;
	audio_sfx(end == PATCHES_LOST ? SFX_ERROR : SFX_CONFIRM);
	return true;   /* (the dialog's confirming key on this frame is not the page's) */
}

static bool full(void) {
	for (int k = 0; k < CROSS_CHOICES; ++k)
		if (!cross_choice()->file[k][0]) return false;
	return true;
}

const char *options_cross_note(int kind) {
	if (kind == LINE_CROSS_FILES) return options_word(choosing ? OW_CROSS_OPEN : said ? (OptionsWord)said : launcher_cross_can() ? OW_CROSS_PICK : OW_CROSS_PUT);
	if (of(kind)->gone) return options_word(OW_CROSS_GONE_NOTE);
	if (custom_cross_failed(of(kind)->file)) return options_word(OW_CROSS_FAILED_NOTE);
	return options_word(is_on(kind) ? OW_CROSS_ON_NOTE : full() ? OW_CROSS_FULL_NOTE : OW_CROSS_OFF_NOTE);
}

const char *options_cross_name(int kind) {
	static char s[CROSSMOD_NAME + 8];
	if (kind == LINE_CROSS_FILES) return options_word(OW_CROSS_FILES);
	if (of(kind)->gone) return of(kind)->name;
	snprintf(s, sizeof s, "%sCross", of(kind)->name);
	return s;
}

const char *options_cross_word(int kind) { return kind == LINE_CROSS_FILES ? "crossfiles" : "customcross"; }
