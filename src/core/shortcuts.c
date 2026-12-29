/* The Shortcuts screen's flow (shortcuts.h). */
#include "shortcuts.h"

#include <string.h>

#include "audio.h"
#include "buttons.h"
#include "display.h"
#include "pads.h"
#include "platform.h"
#include "setting_box.h"
#include "shortcuts_state.h"

_Static_assert((int)PAD_FAST == (int)KEYS_FAST && (int)PAD_ROWS == (int)KEYS_ROWS, "a shortcut's row is the same on a pad and a keyboard");

ShortcutsState S;

bool shortcuts_shown(void) { return S.open; }

/* ---- the buttons left over ---- */

/* The keyboard as it is in play */
static const KeyMap *keys(void) {
	static KeyMap k;
	platform_keys_get(&k);
	return &k;
}

/* None of the GBA's buttons, and no part of a chord of the desktop's */
static bool key_spare(int sc) {
	if (sc > SDL_SCANCODE_KP_PERIOD && sc != SDL_SCANCODE_LCTRL && sc != SDL_SCANCODE_RCTRL && sc != SDL_SCANCODE_LSHIFT && sc != SDL_SCANCODE_RSHIFT) return false;
	return sc != SDL_SCANCODE_PRINTSCREEN && platform_key_free(sc) && !platform_key_on_gba(keys(), sc);
}

/* A pad's guide button is its system's */
static bool spare(int tab, int button) {
	if (tab == TAB_KEYS) return key_spare(button);
	return !(S.pad.family != PAD_FAMILY_RAW && button == PAD_GUIDE) && !padmap_on_gba(pads_map(), S.pad.family, button);
}

int shortcuts_of(int row) {
	if (row < 0 || row >= S.n) return -1;
	return S.tab == TAB_KEYS ? platform_key_shortcut(keys(), S.button[row]) : padmap_shortcut(pads_map(), S.pad.family, S.button[row]);
}

const char *shortcuts_word(int row) {
	if (row < 0 || row >= S.n) return "-";
	return S.tab == TAB_KEYS ? device_key_word(S.button[row]) : padmap_label_of(S.pad.family, S.pad.style, S.button[row]);
}

/* A button's row, given one at the list's end where it has none: its place, -1 where the list is full */
static int row_of(int button) {
	for (int i = 0; i < S.n; ++i)
		if (S.button[i] == button) return i;
	if (S.n >= SHORTCUT_BUTTONS) return -1;
	S.button[S.n] = button;
	return S.n++;
}

static void list_if(int button, bool there) {
	if (there && spare(S.tab, button)) row_of(button);
}

/* A pad's: those it has, the face buttons first. What few pads have, or a
 * system keeps to itself, has a row once it does something or is pressed. */
static void list_pad(void) {
	static const uint8_t order[] = { PAD_X, PAD_Y, PAD_A, PAD_B, PAD_LEFTSHOULDER, PAD_RIGHTSHOULDER, PAD_LEFTTRIGGER, PAD_RIGHTTRIGGER,
		PAD_LEFTSTICK, PAD_RIGHTSTICK, PAD_MISC1 + 1, PAD_MISC1 + 2, PAD_MISC1 + 3, PAD_MISC1 + 4, PAD_START, PAD_BACK };
	bool raw = S.pad.family == PAD_FAMILY_RAW;
	for (size_t i = 0; !raw && i < sizeof order; ++i) list_if(order[i], pads_has(order[i]));
	for (int i = 0; raw && i < PAD_RAW_HAT; ++i) list_if(i, pads_has(i));
	for (int i = 0; i < padmap_inputs(S.pad.family); ++i) list_if(i, pads_has(i) && padmap_shortcut(pads_map(), S.pad.family, i) >= 0);
}

/* A keyboard's: the keys that do something, then the first five numbers */
static void list_keys(void) {
	for (int own = KEYS_FAST; own < KEYS_ROWS; ++own)
		for (int i = 0; i < KEYS_PER; ++i) list_if(platform_keys_slot(NULL, own, i), platform_keys_slot(NULL, own, i) != 0);
	for (int i = 0; i < 5; ++i) list_if(SDL_SCANCODE_1 + i, true);
}

static void list(int tab) {
	S.tab = tab;
	S.n = S.at = S.top = 0;
	if (tab == TAB_KEYS) list_keys();
	else list_pad();
}

void shortcuts_open(void) {
	memset(&S, 0, sizeof S);
	S.open = true;
	device_pad(&S.pad);
	list(device_tab_first(&S.pad));
	audio_sfx(SFX_SELECT);
}

/* ---- a shortcut set, in play and kept at once ---- */

static bool put(int button, int own) {
	if (S.tab == TAB_KEYS) {
		KeyMap k = *keys();
		if (!platform_key_shortcut_set(&k, button, own)) return false;
		platform_keys_set(&k);
		return true;
	}
	PadMap m = *pads_map();
	if (!padmap_shortcut_set(&m, S.pad.family, button, own)) return false;
	pads_set_map(&m);
	pads_save();
	return true;
}

/* The next one (`d` 1) or the one before (-1), none between the last and
 * the first; one this system lacks, or that has all the buttons it takes,
 * is passed over */
static void turn(int d) {
	if (!S.n) return;
	const int count = 1 + PAD_ROWS - PAD_FAST;   /* (none, then each) */
	int own = shortcuts_of(S.at), at = own < 0 ? 0 : 1 + own - PAD_FAST;
	for (int i = 0; i < count; ++i) {
		at = (at + d + count) % count;
		own = at ? PAD_FAST + at - 1 : -1;
		if ((own != PAD_TILT || display_has_tilt()) && put(S.button[S.at], own)) break;
	}
	audio_sfx(SFX_CURSOR);
}

/* the cursor on that row, the list scrolled to it */
static void put_cursor(int row) {
	S.at = row;
	if (S.at < S.top) S.top = S.at;
	if (S.at >= S.top + SHORTCUT_ROWS) S.top = S.at - SHORTCUT_ROWS + 1;
}

/* The tab's device as it came, the cursor on the button it was on where that still has a row */
static void defaults(void) {
	int button = S.n ? S.button[S.at] : -1;
	if (S.tab == TAB_KEYS) {
		KeyMap k = *keys();
		platform_keys_default_half(&k, true);
		platform_keys_set(&k);
	} else {
		PadMap m = *pads_map();
		padmap_default_half(&m, S.pad.family, true);
		pads_set_map(&m);
		pads_save();
	}
	list(S.tab);
	for (int i = 0; i < S.n; ++i)
		if (S.button[i] == button) put_cursor(i);
}

/* ---- the frame ---- */

static void leave(void) {
	S.open = false;
	audio_sfx(SFX_CANCEL);
}

static void go_to(int row) {
	if (row < 0) return;
	if (row != S.at) audio_sfx(SFX_CURSOR);
	put_cursor(row);
}

static void show_tab(int tab) {
	if (!KEYS || tab == S.tab) return;
	list(tab);
	audio_sfx(SFX_CURSOR);
}

/* A spare button or key pressed: its row under the cursor, on its device's
 * tab. What works the screen itself in this press does that instead. */
static bool pressed_one(void) {
	if (P.menu_pressed & (BTN_A | BTN_B | BTN_START | BTN_UP | BTN_DOWN | BTN_LEFT | BTN_RIGHT)) return false;
	PadPress p[8];
	int k[8], n = pads_presses(p, 8), nk = KEYS ? platform_keys_pressed(k, 8) : 0;
	for (int i = 0; i < n + nk; ++i) {
		int tab = i < n ? TAB_PAD : TAB_KEYS, button = i < n ? p[i].input : k[i - n];
		if ((tab == TAB_PAD && p[i].family != S.pad.family) || !spare(tab, button)) continue;
		show_tab(tab);
		go_to(row_of(button));
		return true;
	}
	return false;
}

static void answer(bool yes) {
	S.asking = false;
	audio_sfx(yes ? SFX_SELECT : SFX_CANCEL);
	if (yes) defaults();
}

static void ask(void) {
	S.asking = true;
	S.yes = false;
	audio_sfx(SFX_SELECT);
}

void shortcuts_update(void) {
	++S.t;
	int family = S.pad.family, style = S.pad.style;
	bool there = S.pad.there;
	device_pad(&S.pad);
	/* (another pad taken up: its own buttons) */
	if (S.tab == TAB_PAD && (family != S.pad.family || style != S.pad.style || there != S.pad.there)) list(TAB_PAD);
	if (S.asking) {
		BoxTap given = setting_box_answer(&S.yes);
		if (given != BOX_NONE) answer(given == BOX_YES);
		return;
	}
	if (pressed_one()) return;
	uint32_t pr = P.menu_pressed, rep = P.menu_repeat;
	if (pr & BTN_B) leave();
	else if (pr & (BTN_L | BTN_R)) show_tab(!S.tab);
	else if (pr & BTN_START) ask();
	else if ((rep & (BTN_UP | BTN_DOWN)) && S.n) go_to((S.at + (rep & BTN_UP ? S.n - 1 : 1)) % S.n);
	else if (pr & (BTN_A | BTN_RIGHT)) turn(1);
	else if (pr & BTN_LEFT) turn(-1);
}

void shortcuts_back(void) {
	if (S.asking) answer(false);
	else leave();
}

void shortcuts_tap(int x, int y) {
	int at = shortcuts_tap_at(x, y);
	if (at == SHORTCUT_YES || at == SHORTCUT_NO) answer(at == SHORTCUT_YES);
	else if (at == SHORTCUT_DEFAULT) ask();
	else if (at <= SHORTCUT_TAB) show_tab(SHORTCUT_TAB - at);
	else if (at >= 0) {
		go_to(at);
		turn(1);
	}
}
