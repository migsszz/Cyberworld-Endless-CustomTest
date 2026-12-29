/* Options' Accessibility page (options_state.h): assist.h's lines, each
 * turned from one choice to the next, in play and in settings.ini at once. */
#include "options_state.h"

#include <stdio.h>

#include "assist.h"
#include "game.h"
#include "options_assist_text.h"
#include "platform.h"
#include "settings_line.h"

static Assist of(int kind) { return (Assist)(kind - LINE_ASSIST); }

/* (the filter's strength once there is one) */
int options_assist_lines(int *kinds) {
	_Static_assert(ASSIST_COUNT <= LINES_MAX, "the page's lines fit the list");
	int n = 0;
	for (int a = 0; a < ASSIST_COUNT; ++a)
		if (a != ASSIST_STRENGTH || assist_choice(ASSIST_COLOURS)) kinds[n++] = LINE_ASSIST + a;
	return n;
}

bool options_assist_colours(int kind) { return kind == LINE_ASSIST + ASSIST_COLOURS || kind == LINE_ASSIST + ASSIST_STRENGTH; }

static void keep(Assist a, int choice) {
	char path[600];
	assist_set(a, choice);
	snprintf(path, sizeof path, "%s/settings.ini", g_data_dir);
	settings_line_write(path, assist_key(a), assist_word(a, assist_choice(a)), assist_setting_note(a));
	platform_persist();
}

void options_assist_turn(int kind, int dir) {
	int n = assist_choices(of(kind));
	keep(of(kind), (assist_choice(of(kind)) + (dir < 0 ? n - 1 : 1)) % n);
}

void options_assist_defaults(void) {
	for (int a = 0; a < ASSIST_COUNT; ++a)
		if (assist_choice((Assist)a)) keep((Assist)a, 0);
}

const char *options_assist_name(int kind) { return assist_name(of(kind)); }

const char *options_assist_value(int kind) { return assist_value(of(kind), assist_choice(of(kind))); }

const char *options_assist_word(int kind) { return assist_key(of(kind)); }

bool options_assist_rests(int kind) { return assist_plays(of(kind)) && assist_rests(); }

const char *options_assist_note(int kind) {
	return options_assist_rests(kind) ? assist_rest_note() : assist_note(of(kind), assist_choice(of(kind)));
}

const char *options_assist_label(int kind) { return assist_plays(of(kind)) ? assist_single_label() : NULL; }
