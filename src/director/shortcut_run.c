/* The shortcuts in a run (shortcut_run.h). */
#include "shortcut_run.h"

#include "area_game.h"
#include "audio.h"
#include "bn6.h"
#include "bn6_pet.h"
#include "boss.h"
#include "camp.h"
#include "capsule.h"
#include "cinema.h"
#include "director_hold.h"
#include "director_state.h"
#include "display.h"
#include "emu.h"
#include "pet_menu.h"
#include "pet_options.h"
#include "platform.h"

#define DARK 8          /* updates the picture takes into the dark, and out of it */
#define KEY_HELD 3      /* frames a key is pressed for the player, */
#define KEY_GAP 6       /* ... and from one to the next, till the screen takes it */
#define WAY_MOST 600    /* frames a way takes at most: past them the player has the game as it stands */
#define PRESSED (KEY_A | KEY_B | KEY_SELECT | KEY_START | KEY_L | KEY_R)

/* The game's screens on the way: the map, the PET's menu, a page of the
 * PET's (AT_PAGE + BN6_SUBMENU_*), or between two */
enum { AT_OTHER, AT_MAP, AT_PET, AT_PAGE = 0x100 };

/* A button's page: the menu's entry that leads to it, the page that one
 * opens, and the page itself, A pressed from the one to the other */
typedef struct { uint32_t button; const char *name; int entry, page; } Page;
static const Page pages[] = {
	{ BTN_FOLDER, "folder", PM_FOLDER, AT_PAGE + BN6_SUBMENU_EDIT },
	{ BTN_SUBCHIP, "subchip", PM_SUBCHIP, AT_PAGE + BN6_SUBMENU_SUBCHIP },
	{ BTN_NAVICUST, "navicust", PM_MEGAMAN, AT_PAGE + BN6_SUBMENU_NAVICUST },
};
#define PAGES (int)(sizeof pages / sizeof *pages)

typedef enum { OFF, SHUT, GOING, THERE, BACK, OPEN } Step;
static struct {
	Step step;
	const Page *page;
	int dark;           /* of DARK, while SHUT and OPEN */
	int t, last;        /* frames of the way under way, and the last one's */
	int since, held;    /* frames since a key was pressed for the player, and those it has left */
	uint32_t key;       /* ... the key */
	uint32_t hush;      /* the player's keys held as the page or the map came, theirs again once let go */
	uint32_t made;      /* the core's pictures as it came: the way's frames made none */
} Q;

bool shortcut_run_moving(void) { return Q.step == GOING || Q.step == BACK; }

bool shortcut_run_black(void) { return shortcut_run_moving() || ((Q.step == THERE || Q.step == OPEN) && emu_pictures() == Q.made); }

int shortcut_run_dark(void) { return Q.step == SHUT || Q.step == OPEN ? 16 * Q.dark / DARK : 0; }

static int where(void) {
	int mode = main_mode();
	if (mode == BN6_MODE_SUBMENU) return AT_PAGE + emu_read8(emu_read32(BN6_TOOLKIT + BN6_TOOLKIT_SUBMENU));
	if (mode != BN6_MODE_GAME) return AT_OTHER;
	return emu_read8(BN6_GAMESTATE) == BN6_SUB_PET ? AT_PET : on_map() ? AT_MAP : AT_OTHER;
}

/* MegaMan or Lan free on the map, where START opens BN6's PET */
static bool free_now(void) {
	return D.active && !D.lab && !D.warping && !D.arrival_hold && !camp_playing() && !boss_cinematic() && !area_game_scene() && on_map() &&
		hold_save_ok() && cinema_input_mode() == CINEMA_FREE;
}

static void way(Step step) {
	Q.step = step;
	Q.t = Q.held = 0;
	Q.since = KEY_GAP;
}

static void tilt(void) {
	if (!display_has_tilt()) return;
	display_tilt_keep(!display_tilt());
	audio_sfx(display_tilt() ? SFX_CONFIRM : SFX_CANCEL);
	/* (a battle shows it itself) */
	CapsuleLine line = { CAPSULE_PLAIN, NULL, "Battle tilt", "" };
	snprintf(line.value, sizeof line.value, "%s", display_tilt() ? "ON" : "OFF");
	if (on_map()) capsule_say("tilt", &line, 90);
}

static void page_pressed(void) {
	for (int i = 0; i < PAGES; ++i) {
		if (!btn_pressed(pages[i].button)) continue;
		if (!free_now()) { audio_sfx(SFX_ERROR); return; }
		audio_sfx(SFX_SELECT);
		Q.page = &pages[i];
		Q.step = SHUT;
		Q.dark = 0;
		pet_menu_lead(Q.page->entry);
		return;
	}
}

bool shortcut_run_update(bool visiting) {
	if (Q.step == SHUT) {
		if (++Q.dark >= DARK) way(GOING);
		return Q.step == SHUT;
	}
	if (Q.step == OPEN && --Q.dark <= 0) Q.step = OFF;
	if (shortcut_run_moving() || visiting) return false;
	if (btn_pressed(BTN_TILT)) tilt();
	if (btn_pressed(BTN_OPTIONS)) { pet_options_open(); return true; }
	if (Q.step == OFF) page_pressed();
	/* (its button again on the page: B, as it came) */
	if (Q.step == THERE && btn_pressed(Q.page->button)) {
		Q.key = KEY_B;
		Q.held = KEY_HELD;
	}
	return Q.step == SHUT;
}

/* The next key on the way in: START on the map, A on the PET's menu, whose
 * cursor is led to the page's entry, and on the page before it */
static uint32_t key_in(int at) { return at == AT_MAP ? KEY_START : at == AT_OTHER ? 0 : KEY_A; }
static uint32_t key_back(int at) { return at == AT_MAP || at == AT_OTHER ? 0 : KEY_B; }

uint32_t shortcut_run_keys(uint32_t keys) {
	if (!shortcut_run_moving()) {
		Q.hush &= keys;
		keys &= ~Q.hush;
	}
	if (Q.held > 0) { --Q.held; return shortcut_run_moving() ? Q.key : keys | Q.key; }
	if (!shortcut_run_moving()) return keys;
	if (Q.since < KEY_GAP) return 0;
	Q.key = Q.step == GOING ? key_in(where()) : key_back(where());
	if (!Q.key) return 0;
	Q.held = KEY_HELD - 1;
	Q.since = 0;
	return Q.key;
}

/* The page or the map has come: the player's again, their pressed keys once let go */
static void come(Step step) {
	Q.last = Q.t;
	Q.step = step;
	Q.hush = PRESSED;
	Q.dark = DARK;
	Q.held = 0;
	Q.made = emu_pictures();
	if (step == OPEN) pet_menu_lead(-1);
}

void shortcut_run_frame(void) {
	if (Q.step != THERE && !shortcut_run_moving()) return;
	int at = where();
	if (Q.step == THERE) {
		if (at != Q.page->page) way(BACK);
		return;
	}
	++Q.t;
	++Q.since;
	if (Q.step == GOING && at == Q.page->page) come(THERE);
	else if (Q.step == BACK && at == AT_MAP && !bn6_held()) come(OPEN);
	else if (Q.t >= WAY_MOST) come(OPEN);
}

void shortcut_run_leave(void) {
	pet_menu_lead(-1);
	Q = (__typeof__(Q)){ 0 };
}

void shortcut_run_describe(FILE *f) {
	static const char *const words[] = { "off", "shut", "going", "there", "back", "open" };
	fprintf(f, "shortcut %s %s frames %d\nbattletilt %s\n", words[Q.step], Q.page ? Q.page->name : "-", Q.last, display_tilt() ? "on" : "off");
}
