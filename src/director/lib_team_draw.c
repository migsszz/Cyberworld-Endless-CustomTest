/* The Liberation mode's TEAM screen's picture (lib_team_screen.h), its
 * sibling the board's team pick (liberation_pick_draw.c): BN6's screen frame,
 * its band TEAM with how many dive, the list's window on the left, each
 * place numbered and its Navi gold as the ChipFolder's own is, the bench
 * under a rule, the row taken up in BN6's EQUIP corners; on the right the
 * cursor's Navi. Drawing changes nothing. */
#include "lib_team_screen.h"

#include "custom_hero.h"
#include "liberation_team.h"
#include "pet_look.h"
#include "pet_panel.h"
#include "platform.h"

#define WIN_X 7
#define WIN_Y 17
#define WIN_W 112
#define ROW_H 13
#define WIN_H (2 * LOOK_FRAME + 4 + (TEAM_ROWS_SHOWN + 1) * ROW_H)
#define ROW_Y (WIN_Y + LOOK_FRAME + 2 + ROW_H)
#define CURSOR_X 11
#define MARK_X 23
#define NAME_X 32
#define SIDE_X (WIN_X + WIN_W + 3)
#define SIDE_W (CORE_W - SIDE_X - 7)

/* A word at the right of BN6's own screen band */
void lib_team_band(int x0, int y0, const char *s) {
	look_caps(x0 + CORE_W - 12 - look_caps_width(s), y0 + 6, s, LOOK_GOLD, LOOK_GREEN_LO);
}

static void row(int x0, int y, int i) {
	char place[12];
	bool seat = i < TV.places, out = TV.left[i] < 0;
	const char *name = TV.navi[i] ? lib_navi_name(TV.navi[i]) : "Open";
	if (seat) {
		snprintf(place, sizeof place, "%d", i + 2);
		look_caps(x0 + MARK_X, y + 5, place, LOOK_EDGE_HI, LOOK_SHADE);
	}
	look_text(x0 + NAME_X, y, name, out || !TV.navi[i] ? LOOK_DIM : seat ? LOOK_GOLD : LOOK_TEXT, LOOK_SHADE, TEXT_LEFT);
	if (i == TV.taken) look_corners(x0 + NAME_X - 4, y - 1, look_text_width(name) + 8, ROW_H + 1);
	if (i == TV.cursor) look_cursor(x0 + CURSOR_X, y + 2);
}

void lib_team_screen_draw(void) {
	if (!TV.shown) return;
	int x0 = P.core_x, y0 = P.core_y, seated = 1;
	for (int i = 0; i < TV.places; ++i) seated += TV.navi[i] && TV.left[i] >= 0;
	char count[24];
	snprintf(count, sizeof count, "%d/%d", seated, TV.board ? TV.places + 1 : LIB_TEAM_MATES + 1);
	pet_panel_draw(x0, y0, "TEAM");
	lib_team_band(x0, y0, count);
	SDL_Rect win = { x0 + WIN_X, y0 + WIN_Y, WIN_W, WIN_H };
	look_window(win.x, win.y, win.w, win.h, 0, TV.n > TEAM_ROWS_SHOWN);
	/* (MegaMan dives on every one: his row takes no cursor) */
	look_caps(x0 + MARK_X, y0 + ROW_Y - ROW_H + 5, "1", LOOK_EDGE_HI, LOOK_SHADE);
	look_text(x0 + NAME_X, y0 + ROW_Y - ROW_H, custom_hero_worn() ? custom_hero_worn() : "MegaMan", LOOK_TEXT, LOOK_SHADE, TEXT_LEFT);
	for (int r = 0; r < TEAM_ROWS_SHOWN && TV.first + r < TV.n; ++r) {
		int i = TV.first + r, y = y0 + ROW_Y + r * ROW_H;
		if (i == TV.places && r) look_rule(x0 + MARK_X, y - 1, WIN_W - 32, LOOK_EDGE);
		row(x0, y, i);
	}
	look_scroll(win, 0, TV.first, TEAM_ROWS_SHOWN, TV.n);
	int navi = TV.n ? TV.navi[TV.cursor] : 0;
	if (navi) lib_navi_card(x0, y0, navi, TV.act, TV.left[TV.cursor]);
	else {
		SDL_Rect page = look_info(x0 + SIDE_X, y0 + WIN_Y, SIDE_W, 44, TV.n ? "OPEN PLACE" : "NO ALLIES");
		look_wrapped(TV.n ? "Allies join at the Navi Pull" : "MegaMan dives alone", page.x + 4, page.y + 3, page.w - 8, 3, LOOK_TEXT, LOOK_SHADE);
	}
	look_fade_in(x0, y0, CORE_W, CORE_H, TV.t);
}
