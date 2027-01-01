/* The pull's picture (lib_pull.h): BN6's screen frame, its band PULL. To
 * pay: the two purses in the window on the left with what one costs, the
 * cursor's chances under them, and on the right the allies found and when
 * the next comes for sure. Then the capsule at work, and what came, an
 * ally on the TEAM screen's card, a chip by its own picture, a program by
 * its shape. Drawing changes nothing. */
#include "lib_pull.h"

#include <ctype.h>
#include <stdio.h>
#include <string.h>

#include "data.h"
#include "director.h"
#include "gfx.h"
#include "lib_team_screen.h"
#include "liberation_team.h"
#include "navicust.h"
#include "pet_look.h"
#include "pet_panel.h"
#include "platform.h"
#include "rom.h"
#include "second_art.h"
#include "second_card.h"

#define LEFT 7
#define TOP 17
#define LEFT_W 126
#define RIGHT (LEFT + LEFT_W + 3)
#define RIGHT_W (CORE_W - RIGHT - 7)

static void purse(int x, int y, int p) {
	char w[24];
	bool lit = PV.pay == p, can = PV.free > 0 || PV.have[p] >= PV.cost[p];
	if (lit) {
		fill_rect(x, y - 1, LEFT_W - 10, 22, LOOK_NAVY_LO);
		look_cursor(x + 2, y + 5);
	}
	look_caps(x + 16, y + 1, p ? "BUGFRAGS" : "ZENNY", LOOK_EDGE_HI, LOOK_NAVY_LO);
	snprintf(w, sizeof w, "%d", PV.have[p]);
	look_text(x + 16, y + 7, w, LOOK_TEXT, LOOK_SHADE, TEXT_LEFT);
	if (PV.free > 0) snprintf(w, sizeof w, "Free");
	else snprintf(w, sizeof w, p ? "%d" : "%dz", PV.cost[p]);
	look_caps(x + LEFT_W - 14 - look_caps_width("A PULL"), y + 1, "A PULL", LOOK_EDGE_HI, LOOK_NAVY_LO);
	look_text(x + LEFT_W - 14, y + 7, w, can ? LOOK_GOLD : LOOK_DIM, LOOK_SHADE, TEXT_RIGHT);
}

static void chances(int x, int y) {
	static const char *const names[PULL_KINDS] = { "New ally", "Battle chip", "Program" };
	int odds[PULL_KINDS];
	bool sure = lib_pull_sure(PV.left);
	lib_pull_odds(PV.pay, PV.left, odds);
	SDL_Rect r = look_info(x, y, LEFT_W, 62, "CHANCES");
	fill_rect(r.x + 1, r.y + 1, r.w - 2, r.h - 1, LOOK_PAGE);
	for (int k = 0; k < PULL_KINDS; ++k) {
		char w[8];
		snprintf(w, sizeof w, "%d%%", sure ? (k == PULL_ALLY ? 100 : 0) : odds[k]);
		look_text(r.x + 5, r.y + 2 + k * 16, names[k], LOOK_INK, LOOK_INK_SHADE, TEXT_LEFT);
		look_text(r.x + r.w - 5, r.y + 2 + k * 16, w, LOOK_INK, LOOK_INK_SHADE, TEXT_RIGHT);
	}
}

static void allies(int x, int y) {
	char w[64];
	SDL_Rect r = look_info(x, y, RIGHT_W, 30, "ALLIES");
	fill_rect(r.x + 1, r.y + 1, r.w - 2, r.h - 1, LOOK_PAGE);
	snprintf(w, sizeof w, "%d of %d", PV.allies - PV.left, PV.allies);
	look_text(r.x + 5, r.y + 3, w, LOOK_INK, LOOK_INK_SHADE, TEXT_LEFT);
	r = look_info(x, y + 34, RIGHT_W, 58, "NEXT ALLY");
	fill_rect(r.x + 1, r.y + 1, r.w - 2, r.h - 1, LOOK_PAGE);
	int in = PULL_SURE - run.lib_dry;
	if (!PV.left) snprintf(w, sizeof w, "All here!");
	else if (lib_pull_sure(PV.left)) snprintf(w, sizeof w, "This pull for sure!");
	else snprintf(w, sizeof w, "Within %d pulls", in);
	look_wrapped(w, r.x + 5, r.y + 3, r.w - 8, 3, LOOK_INK, LOOK_INK_SHADE);
}

static void ask(int x0, int y0) {
	look_window(x0 + LEFT, y0 + TOP, LEFT_W, 54, 0, false);
	purse(x0 + LEFT + 5, y0 + TOP + 6, PULL_ZENNY);
	purse(x0 + LEFT + 5, y0 + TOP + 29, PULL_BUGFRAGS);
	chances(x0 + LEFT, y0 + TOP + 58);
	allies(x0 + RIGHT, y0 + TOP);
	char w[24];
	if (PV.free > 0) {
		snprintf(w, sizeof w, "%d FREE", PV.free);
		lib_team_band(x0, y0, w);
	}
	look_hint(x0 + RIGHT + 2, y0 + 117, "A", "Pull");
	look_hint(x0 + RIGHT + 2, y0 + 128, "B", "Leave");
}

/* The capsule at work: the allies' faces through its window, slower and
 * slower, in rings closing on it */
static void turning(int x0, int y0) {
	SDL_Rect r = look_window(x0 + LEFT, y0 + TOP, CORE_W - 2 * LEFT, 120, 0, false);
	int cx = r.x + r.w / 2, cy = r.y + r.h / 2, face = 0;
	for (int k = 0; k < 3; ++k) {
		int s = 54 - (PV.turn + k * 9) % 27, w = s * 3 / 2;
		SDL_Color c = k & 1 ? LOOK_EDGE_HI : LOOK_EDGE;
		fill_rect(cx - w, cy - s, 2 * w, 1, c);
		fill_rect(cx - w, cy + s - 1, 2 * w, 1, c);
		fill_rect(cx - w, cy - s, 1, 2 * s, c);
		fill_rect(cx + w - 1, cy - s, 1, 2 * s, c);
	}
	for (int t = 0, step = 3; t + step <= PV.turn; t += step, step += face % 3 == 0) ++face;
	lib_navi_face(lib_ally_navi((face * 5 + run.lib_pulls) % LIB_ALLIES), cx - 20, cy - 24);
	look_corners(cx - 24, cy - 28, 48, 56);
}

static void got(int x0, int y0) {
	static const char *const what[PULL_KINDS] = { "NEW ALLY", "BATTLE CHIP", "NAVICUST" };
	char name[48], line[160];
	const char *about = NULL;
	bool ally = PV.kind == PULL_ALLY;
	int w = ally ? 112 : CORE_W - 2 * LEFT;
	SDL_Rect r = look_window(x0 + LEFT, y0 + TOP, w, 116, 0, false);
	look_caps(r.x + 6, r.y + 5, what[PV.kind], LOOK_EDGE_HI, LOOK_NAVY_LO);
	if (ally) {
		snprintf(name, sizeof name, "%s", lib_navi_name(PV.id));
		about = PV.seated ? "Joined the team!" : "Waits on the bench. Set the team in the PET";
		lib_navi_card(x0, y0, PV.id, (run.depth - 1) % CYCLE_LAYERS / 3, 0);
	} else if (PV.kind == PULL_CHIP) {
		ChipInfo ci;
		chip_info(PV.id, &ci);
		snprintf(name, sizeof name, "%s %c", ci.name, PV.code == 26 ? '*' : 'A' + PV.code);
		about = "It's in the Pack";
		second_chip_art(PV.id, r.x + r.w - 68, r.y + 10, 1);
	} else {
		NaviShape s;
		program_name(PV.id / 4, name, sizeof name);
		about = navicust_about(PV.id / 4);
		/* (its line begins with its own name, which stands above) */
		const char *rest = about ? strstr(about, ": ") : NULL;
		if (rest && !strncmp(about, name, strlen(name))) {
			snprintf(line, sizeof line, "%s", rest + 2);
			line[0] = (char)toupper((unsigned char)line[0]);
			about = line;
		}
		if (navicust_shape(PV.id, &s)) second_program_shape_large(&s, r.x + r.w - 68, r.y + 10);
	}
	look_text(r.x + 6, r.y + 14, name, LOOK_GOLD, LOOK_SHADE, TEXT_LEFT);
	if (about) look_wrapped(about, r.x + 6, r.y + 32, ally ? r.w - 10 : r.w - 84, 5, LOOK_TEXT, LOOK_SHADE);
	look_hint(x0 + LEFT + 4, y0 + 138, "A", "OK");
}

void director_draw_pull(void) {
	if (!PV.shown) return;
	int x0 = P.core_x, y0 = P.core_y;
	pet_panel_draw(x0, y0, "NAVI PULL");
	if (PV.step == PULL_ASK) ask(x0, y0);
	else if (PV.step == PULL_TURN) turning(x0, y0);
	else got(x0, y0);
	look_fade_in(x0, y0, CORE_W, CORE_H, PV.t);
}
