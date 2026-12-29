/* The Shortcuts screen's picture (shortcuts_state.h), a line of Options'
 * turned round: the button at the left, what it does at the right between
 * the PET's small arrows, and in the information box what that is; where a
 * tap lands on them. Drawing changes nothing. */
#include "shortcuts.h"

#include "controls_glyph.h"
#include "device_shown.h"
#include "options_text.h"
#include "padmap.h"
#include "pet_panel.h"
#include "platform.h"
#include "setting_box.h"
#include "shortcuts_state.h"

/* where it draws, from the picture's corner */
#define WIN_X   7
#define WIN_Y   30
#define WIN_W   (CORE_W - 14)
#define ROW_H   13
#define ROW_Y   (WIN_Y + LOOK_FRAME + 2)
#define WIN_H   (SHORTCUT_ROWS * ROW_H + 12)
#define LABEL_X 24
#define LABEL_W 84
#define VALUE_R (CORE_W - 32)   /* a value's right edge, the arrow after it */
#define BOX_Y   (WIN_Y + WIN_H + 3)

static const struct { OptionsWord name, note; const char *state; } does[1 + PAD_ROWS - PAD_GBA] = {
	{ OW_NONE, OW_NONE_DOES, "none" },
	{ OW_FAST, OW_FAST_DOES, "fast" },
	{ OW_CAPSULE, OW_CAPSULE_DOES, "capsule" },
	{ OW_FOLDER, OW_FOLDER_DOES, "folder" },
	{ OW_SUBCHIP, OW_SUBCHIP_DOES, "subchip" },
	{ OW_NAVICUST, OW_NAVICUST_DOES, "navicust" },
	{ OW_TITLE, OW_OPTIONS_DOES, "options" },
	{ OW_TILT, OW_TILT_DOES, "tilt" },
};
/* (a shortcut's place there, none the first) */
static int place(int own) { return own < PAD_GBA || own >= PAD_ROWS ? 0 : 1 + own - PAD_GBA; }

const char *shortcut_name(int own) { return options_word(does[place(own)].name); }

static SettingBox info_box(int x0, int y0) {
	return (SettingBox){ .x = x0 + WIN_X, .y = y0 + BOX_Y, .w = WIN_W, .h = CORE_H - 6 - BOX_Y, .resets = !S.asking };
}

int shortcuts_tap_at(int x, int y) {
	SettingBox box = info_box(0, 0);
	switch (setting_box_tap(&box, x, y, S.asking)) {
	case BOX_YES: return SHORTCUT_YES;
	case BOX_NO: return SHORTCUT_NO;
	case BOX_DEFAULT: return SHORTCUT_DEFAULT;
	default: if (S.asking) return SHORTCUT_NOWHERE;
	}
	int tab = device_tab_at(x, y), row = (y - ROW_Y + 2) / ROW_H;
	if (tab >= 0) return SHORTCUT_TAB - tab;
	if (y < ROW_Y - 2 || row >= SHORTCUT_ROWS || S.top + row >= S.n || x < WIN_X || x >= WIN_X + WIN_W) return SHORTCUT_NOWHERE;
	return S.top + row;
}

void shortcuts_describe(FILE *f) {
	if (!S.open) return;
	fprintf(f, "device %s\nbutton %s\ndoes %s\nbuttons %d\n", S.tab == TAB_PAD ? "controller" : "keyboard", shortcuts_word(S.at),
		does[place(shortcuts_of(S.at))].state, S.n);
	if (S.asking) fprintf(f, "defaults %s\n", S.yes ? "yes" : "no");
}

static void row_draw(int x0, int y, int row) {
	int own = shortcuts_of(row);
	device_input_draw(x0 + LABEL_X, y, S.tab == TAB_KEYS ? GLYPH_KEYBOARD : S.pad.style, shortcuts_word(row), LABEL_W, false);
	if (row == S.at && !S.asking) look_cursor(x0 + 10, y + 2);
	setting_value_draw(x0 + VALUE_R, y, shortcut_name(own), own < 0);
}

void shortcuts_draw(void) {
	int x0 = P.core_x, y0 = P.core_y;
	pet_panel_draw(x0, y0, options_word(OW_SHORTCUTS));
	bool lost = S.tab == TAB_PAD && !S.pad.there;
	device_tabs_draw(x0, y0, S.tab, options_word(lost ? OW_NO_PAD : S.tab == TAB_PAD ? OW_FIND_BUTTON : OW_FIND_KEY), lost);
	SDL_Rect win = { x0 + WIN_X, y0 + WIN_Y, WIN_W, WIN_H };
	look_window(win.x, win.y, win.w, win.h, 0, true);
	for (int i = 0; i < SHORTCUT_ROWS && S.top + i < S.n; ++i) row_draw(x0, y0 + ROW_Y + i * ROW_H, S.top + i);
	look_scroll(win, 0, S.top, SHORTCUT_ROWS, S.n);
	SettingBox box = info_box(x0, y0);
	setting_box_draw(&box);
	if (S.asking) setting_box_ask(&box, options_word(OW_ASK_SHORTCUTS), S.yes);
	else setting_box_note(&box, options_word(S.n ? does[place(shortcuts_of(S.at))].note : OW_NO_SPARE));
	look_fade_in(x0, y0, CORE_W, CORE_H, S.t);
}
