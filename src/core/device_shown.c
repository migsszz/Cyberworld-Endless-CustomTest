/* The devices on the settings' screens (device_shown.h). Drawing changes
 * nothing. */
#include "device_shown.h"

#include <SDL.h>
#include <stdio.h>
#include <string.h>

#include "controls_glyph.h"
#include "minifont.h"
#include "padmap.h"
#include "pads.h"
#include "pet_look.h"
#include "platform.h"

void device_pad(PadShown *pad) {
	const char *name;
	pad->there = pads_last(&pad->family, &pad->style, &name);
	if (pad->there) snprintf(pad->name, sizeof pad->name, "%s", name);
	else { pad->family = PAD_FAMILY_XBOX; pad->style = PAD_STYLE_GENERIC; }
}

int device_tab_first(const PadShown *pad) { return KEYS && (P.keyboard_last || !pad->there) ? TAB_KEYS : TAB_PAD; }

/* ---- the tabs ---- */

static int tab_count(void) { return KEYS ? 2 : 1; }
static const char *tab_name(int t) { return t == TAB_PAD ? "Controller" : "Keyboard"; }

/* the tabs as BN6's tags on the body under the band, from its left */
static void tab_span(int t, int *x0, int *x1) {
	int x = 8;
	for (int k = 0; k < t; ++k) x += look_caps_width(tab_name(k)) + 10 + 4;
	*x0 = x;
	*x1 = x + look_caps_width(tab_name(t)) + 10;
}

int device_tab_at(int x, int y) {
	if (y < DEVICE_TABS_Y - 3 || y > DEVICE_TABS_Y + 11) return -1;
	for (int t = 0; t < tab_count(); ++t) {
		int a, b;
		tab_span(t, &a, &b);
		if (x >= a - 2 && x <= b + 2) return t;
	}
	return -1;
}

void device_tabs_draw(int x0, int y0, int tab, const char *note, bool faint) {
	int end = 0;
	for (int t = 0; t < tab_count(); ++t) {
		int a, b;
		tab_span(t, &a, &b);
		look_tag(x0 + a, y0 + DEVICE_TABS_Y, b - a, 9, tab_name(t), t == tab ? LOOK_BAND : LOOK_GREEN_LO);
		end = b;
	}
	char s[48];
	snprintf(s, sizeof s, "%s", note);
	int right = CORE_W - 9, room = right - end - 8;
	/* (a pad's name says what the tab does) */
	char *suffix = strstr(s, " Controller");
	if (suffix && suffix != s && minifont_width(s, 1) > room) *suffix = 0;
	for (size_t n = strlen(s); n > 1 && minifont_width(s, 1) > room; ) s[--n] = 0;
	look_note(x0 + right - minifont_width(s, 1), y0 + DEVICE_TABS_Y + 2, s, faint ? LOOK_GREEN_HI : LOOK_PAGE);
}

/* ---- a button or a key ---- */

const char *device_key_word(int sc) {
	static char s[32];
	static const struct { const char *name, *word; } short_names[] = {
		{ "Return", "Enter" }, { "Backspace", "Bksp" }, { "Left Shift", "L Shift" }, { "Right Shift", "R Shift" },
		{ "Left Ctrl", "L Ctrl" }, { "Right Ctrl", "R Ctrl" }, { "Left Alt", "L Alt" }, { "Right Alt", "R Alt" },
		{ "CapsLock", "Caps" }, { "PageUp", "PgUp" }, { "PageDown", "PgDn" },
	};
	const char *name = SDL_GetScancodeName((SDL_Scancode)sc);
	for (size_t i = 0; i < sizeof short_names / sizeof *short_names; ++i)
		if (!strcmp(name, short_names[i].name)) return short_names[i].word;
	/* ("Keypad Enter" is "KP Enter") */
	if (!strncmp(name, "Keypad ", 7)) { snprintf(s, sizeof s, "KP %s", name + 7); return s; }
	return name;
}

/* `s` cut where it fits `w` pixels */
static void fit(char *s, int w) {
	size_t n = strlen(s);
	while (n > 1 && look_text_width(s) > w) s[--n] = 0;
}

void device_input_draw(int x, int y, int style, const char *words, int w, bool focus) {
	int glyph = controls_glyph(style, words);
	if (glyph) {
		controls_glyph_draw(x, y, glyph, words, false, focus);
		if (strlen(words) <= 2 || look_text_width(words) + GLYPH_WIDTH + 6 > w) return;
		x += GLYPH_WIDTH + 2;
	}
	char s[48];
	snprintf(s, sizeof s, "%s", words);
	fit(s, w - 4);
	look_text(x, y, s, focus ? LOOK_GOLD : !strcmp(s, "-") ? LOOK_DIM : LOOK_TEXT, LOOK_SHADE, TEXT_LEFT);
}
