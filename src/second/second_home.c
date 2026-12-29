/* second_home.h. As BN5 DS's and Operate Shooting Star's PETs rest on
 * their Navi: MegaMan's face from the ROM (drawn as the game runs, never
 * kept in a file), twice as large in a slot; in the town the run's next
 * step and its setup beside it, on the title the profile's record and
 * the games in the Net. While BN6's PET menu is open on the top
 * screen, the home lies dimmed under ACCESSING (issue #83). */
#include "second_home.h"

#include "second.h"
#include "second_card.h"
#include "second_frame.h"
#include "second_state.h"
#include "second_text.h"
#include "text.h"

#define FACE_W 40   /* a mugshot, its origin at its centre (chatbox.h) */
#define FACE_H 48
#define SLOT_W SECOND_FACE_W

void second_mugshot_at(int face, int x, int y, int scale) {
	Sprite *s = face >= 0 ? sprite_get(SPR_MUGSHOT, face) : NULL;
	if (s) sprite_draw_into(s, 0, 0, x, y, 0, scale);
}

void second_mugshot(int face, int x, int y) {
	second_slot(x, y, SLOT_W, SECOND_FACE_H);
	second_mugshot_at(face, x + 3 + FACE_W, y + 3 + FACE_H, 2);
}

void second_mugshot_large(int face, int x, int y) {
	second_slot(x, y, SECOND_FACE_LARGE_W, SECOND_FACE_LARGE_H);
	second_mugshot_at(face, x + SECOND_FACE_LARGE_W / 2, y + SECOND_FACE_LARGE_H / 2, 3);
}

void second_face(int x, int y) { second_mugshot(FACE_MEGAMAN, x, y); }

/* a heading in gold and its lines in white under it, `most` at most and
 * as many as fit above `bottom` (none: left out): the y under them */
static int item_of(const char *head, const char *text, int x, int y, int w, int bottom, int most) {
	int fit = (bottom - y - SECOND_LINE_H) / SECOND_LINE_H;
	if (!text[0] || fit < 1) return y;
	text_draw(x, y, head, PET_GOLD, TEXT_LEFT);
	return second_wrapped(text, x, y + SECOND_LINE_H, w, fit < most ? fit : most, PET_WHITE) + 6;
}

static int item(const char *head, const char *text, int x, int y, int w, int bottom) { return item_of(head, text, x, y, w, bottom, 3); }

int second_request(int x, int y, int w, int bottom) {
	char lines[4][SECOND_WRAP];
	int n = second_wrap(S2.home_job, w, lines, 4);
	return y + (n + 1) * SECOND_LINE_H > bottom ? y : item_of("Request", S2.home_job, x, y, w, bottom + SECOND_LINE_H, n);
}

SDL_Rect second_map_foot(SDL_Rect b) {
	const char *const name[2] = { "Next", "Request" }, *const says[2] = { S2.home_next, S2.home_job };
	char lines[2][2][SECOND_WRAP];
	int n[2], x = b.x + 6, tx = x + text_width(name[1]) + 10;
	if (!second_large(b)) return b;
	for (int i = 0; i < 2; ++i) n[i] = second_wrap(says[i], b.x + b.w - 6 - tx, lines[i], 2);
	int h = (n[0] + n[1]) * SECOND_LINE_H + 5, y = b.y + b.h - h;
	fill_rect(b.x, y, b.w, h, PET_NAVY);
	fill_rect(b.x, y, b.w, 1, PET_LINE);
	y += 3;
	for (int i = 0; i < 2; ++i) {
		if (n[i]) text_draw(x, y, name[i], PET_GOLD, TEXT_LEFT);
		for (int k = 0; k < n[i]; ++k, y += SECOND_LINE_H) text_draw(tx, y, lines[i][k], PET_WHITE, TEXT_LEFT);
	}
	b.h -= h;
	return b;
}

/* The PET's menu open on the top screen: the home behind glass under a
 * band, ACCESSING, as BN5 DS dims its field while its PET menu is open;
 * the band in the frame's own colours, its word in white and BN6's three
 * stripes after it, still (no blink, issue #72). Where the home has the
 * room for it the band stands at its foot, clear of the words, which the
 * glass there leaves to read. */
#define BAND_H (2 * TEXT_H + 8)
static void accessing(SDL_Rect b, bool foot) {
	fill_rect(b.x, b.y, b.w, foot ? b.h - BAND_H : b.h, rgba(0, 20, 28, foot ? 72 : 168));
	const char *word = second_accessing();
	int h = BAND_H, y = foot ? b.y + b.h - h : b.y + (b.h - h) / 2, tw = 2 * text_width(word);
	int x = b.x + (b.w - tw - 12 - SECOND_STRIPES_W) / 2;
	fill_rect(b.x, y, b.w, h, PET_DARK);
	fill_rect(b.x, y, b.w, 1, PET_LINE);
	fill_rect(b.x, y + h - 1, b.w, 1, PET_LINE);
	text_draw_scaled(x, y + 4, word, PET_WHITE, TEXT_LEFT, 2);
	second_stripes(x + tw + 12, y + (h - SECOND_STRIPES_H) / 2);
}

/* A display with the room (second_large): his face three times as large
 * with the next step and the request held beside it; under them the ways
 * and the Net's clock, and the run as far as it has come */
static void home_large(SDL_Rect b) {
	bool open = S2.context == SECOND_PET;
	int x = b.x + 6, y = b.y + 6, w = b.w - 12, tx = x + SECOND_FACE_LARGE_W + 10, tw = x + w - tx;
	int bottom = b.y + b.h - (open ? BAND_H : 0) - 4;
	second_mugshot_large(FACE_MEGAMAN, x, y);
	text_draw_scaled(tx, y, "MegaMan", PET_GOLD, TEXT_LEFT, 2);
	if (S2.home_hour[0]) text_draw(x + w, y + 4, S2.home_hour, PET_CYAN_HI, TEXT_RIGHT);
	int side = item("Next", S2.home_next, tx, y + 32, tw, bottom);
	side = item("Request", S2.home_job, tx, side, tw, bottom);
	y += SECOND_FACE_LARGE_H + 8;
	y = item_of("Ways", S2.home_ways, x, y, w, bottom, 4);
	/* (on a layer, no ways: the run's record; at home where they leave it the room) */
	SecondRow r[6];
	int n = second_status(r, 6, S2.st_max_hp, S2.st_base_hp), rows = (n + 1) / 2 * SECOND_ROW_H;
	int setup = item(second_setup_head(), S2.home_setup, x, y, w, bottom);
	if (setup + rows <= bottom) setup = second_rows_two(r, n, x, setup - 2, w) + 6;
	item("The Net's clock", S2.home_clock, x, setup, w, bottom);
	if (open) accessing(b, true);
}

void second_home_draw(SDL_Rect b) {
	fill_rect(b.x, b.y, b.w, b.h, PET_NAVY);
	if (second_large(b)) {
		home_large(b);
		return;
	}
	int x = b.x + 6, y = b.y + 6, tx = x + SLOT_W + 10, w = b.x + b.w - 6 - tx, bottom = b.y + b.h - 4;
	second_face(x, y);
	text_draw_scaled(tx, y, "MegaMan", PET_GOLD, TEXT_LEFT, 2);
	/* (at home the visit's hour beside his name) */
	if (S2.home_hour[0]) text_draw(b.x + b.w - 6, y + 4, S2.home_hour, PET_CYAN_HI, TEXT_RIGHT);
	/* (the most wanted first, as the panel's height lets them: the 3DS's
	 * is shorter than an Android display's) */
	y = item("Next", S2.home_next, tx, y + 30, w, bottom);
	y = item("Request", S2.home_job, tx, y, w, bottom);
	/* (the rest under the face, the panel's whole width) */
	int below = b.y + 6 + FACE_H * 2 + 12;
	if (y < below) y = below;
	/* (three ways on and the ways back: four lines) */
	y = item_of("Ways", S2.home_ways, x, y, b.w - 12, bottom, 4);
	y = item("The Net's clock", S2.home_clock, x, y, b.w - 12, bottom);
	item(second_setup_head(), S2.home_setup, x, y, b.w - 12, bottom);
	if (S2.context == SECOND_PET) accessing(b, false);
}

bool second_title_draw(int w, int h) {
	second_frame_forget();
	SDL_Rect b = second_frame_rest(w, h, "PET", "Home");
	fill_rect(b.x, b.y, b.w, b.h, PET_NAVY);
	bool large = second_large(b);
	int x = b.x + 6, y = b.y + 6, tx = x + (large ? SECOND_FACE_LARGE_W : SLOT_W) + 10, rw = b.x + b.w - 6 - tx;
	if (large) second_mugshot_large(FACE_MEGAMAN, x, y);
	else second_face(x, y);
	text_draw_scaled(tx, y, "MegaMan", PET_GOLD, TEXT_LEFT, 2);
	SecondRow r[5];
	int n = second_record(r, 5);
	for (int i = 0; i < n; ++i) second_row(tx, y + 30 + i * SECOND_ROW_H, rw, r[i].name, r[i].value);
	if (large) {
		/* (the games by their pages of the Library, as they fill) */
		y += SECOND_FACE_LARGE_H + 10;
		text_draw(x, y, "Library", PET_GOLD, TEXT_LEFT);
		second_library_bars(x, y + SECOND_LINE_H + 3, b.w - 12, false);
		return true;
	}
	second_wrapped(second_nets, x, b.y + b.h - 6 - 2 * SECOND_LINE_H, b.w - 12, 2, PET_CYAN_HI);
	return true;
}

bool second_title_changed(void) { return false; }
