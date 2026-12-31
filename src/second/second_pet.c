/* second_pet.h. BN6's STATUS shows MegaMan's HP and his buster; its
 * Library the chips the game's PET holds, the one under the cursor as a
 * small card. Beside them, what only the run and the profile know: the
 * run's record and where MegaMan's HP comes from, the programs on his
 * board, the Cross the run brought; the Library's chip as a card the size
 * of the Custom screen's (issue #83), with the codes it comes in, which
 * BN6's leaves out, and its copies in the folder and the pack; the
 * profile's Library entry by entry (the run's own Library's pages,
 * src/library/) against what a run can hand out, and what this run added
 * to it. */
#include "second_pet.h"

#include <stdio.h>
#include <string.h>

#include "bn6_faces.h"
#include "forms_screen.h"
#include "forms_text.h"
#include "guardians.h"
#include "run.h"
#include "second_card.h"
#include "second_frame.h"
#include "second_home.h"
#include "second_state.h"
#include "second_text.h"

/* A display with the room (second_large): his face three times as large,
 * and the board's programs a place each, by their colours */
static void status_large(SDL_Rect b) {
	int x = b.x + 6, y = b.y + 6, tx = x + SECOND_FACE_LARGE_W + 10, w = b.x + b.w - 6 - tx;
	second_mugshot_large(FACE_MEGAMAN, x, y);
	text_draw_scaled(tx, y, "MegaMan", PET_GOLD, TEXT_LEFT, 2);
	SecondRow r[6];
	int n = second_status(r, 6, S2.st_max_hp, S2.st_base_hp);
	for (int i = 0; i < n; ++i) second_row(tx, y + 32 + i * SECOND_ROW_H, w, r[i].name, r[i].value);
	second_board_list(x, y + SECOND_FACE_LARGE_H + 10, b.w - 12, b.y + b.h);
}

void second_status_draw(SDL_Rect b) {
	fill_rect(b.x, b.y, b.w, b.h, PET_NAVY);
	if (second_large(b)) {
		status_large(b);
		return;
	}
	int x = b.x + 6, y = b.y + 6, tx = x + SECOND_FACE_W + 10, w = b.x + b.w - 6 - tx;
	second_face(x, y);
	SecondRow r[6];
	int n = second_status(r, 6, S2.st_max_hp, S2.st_base_hp);
	for (int i = 0; i < n; ++i) second_row(tx, y + i * SECOND_ROW_H, w, r[i].name, r[i].value);
	int py = y + (n * SECOND_ROW_H > 104 ? n * SECOND_ROW_H : 104) + 6;
	text_draw(x, py, "On the board", PET_GOLD, TEXT_LEFT);
	second_wrapped(*S2.st_programs ? S2.st_programs : "No programs", x, py + SECOND_LINE_H, b.w - 12, 3, PET_WHITE);
}

/* A display with the room: the chip's copies beside its picture, the
 * Library's pages as they fill under it */
static void library_large(SDL_Rect b) {
	int x = b.x + 6, y = b.y + 6, w = b.w - 12, tx = x + SECOND_LARGE_W + 10;
	if (S2.lib_chip || S2.lib_unseen) {
		int at = second_library_card_large(S2.lib_chip, x, y, w) + 6;
		SecondRow h[2];
		int n = S2.lib_chip ? second_copies(h, 2, S2.lib_folder, S2.lib_pack) : 0;
		for (int i = 0; i < n; ++i) second_row(tx, at + i * SECOND_ROW_H, x + w - tx, h[i].name, h[i].value);
		y += SECOND_LARGE_H + 8;
	}
	y = second_library_bars(x, y, w, true) + 4;
	if (y + 2 * SECOND_LINE_H <= b.y + b.h) second_wrapped(second_library_line(), x, y, w, 2, PET_CYAN_HI);
}

void second_library_draw(SDL_Rect b) {
	fill_rect(b.x, b.y, b.w, b.h, PET_NAVY);
	if (!S2.pet_ready) return;
	if (second_large(b)) {
		library_large(b);
		return;
	}
	int x = b.x + 6, y = b.y + 6, w = b.w - 12;
	/* (the card and the chip's copies stand still as the cursor moves on
	 * and off a number never seen) */
	if (S2.lib_chip || S2.lib_unseen) {
		second_library_card(S2.lib_chip, x, y, w);
		SecondRow h[2];
		int n = S2.lib_chip ? second_copies(h, 2, S2.lib_folder, S2.lib_pack) : 0;
		y = second_rows_two(h, n, x, y + SECOND_CARD_H + 6, w);
		if (!n) y += SECOND_ROW_H;
		y += 4;
	}
	SecondRow r[5];
	y = second_rows_two(r, second_library(r, 5), x, y, w) + 6;
	char lines[4][SECOND_WRAP];
	/* (what the Library is to a run, where the whole of it fits) */
	int k = second_wrap(second_library_line(), w, lines, 4);
	if (y + k * SECOND_LINE_H <= b.y + b.h - 4) second_wrapped(second_library_line(), x, y, w, k, PET_CYAN_HI);
}

bool second_forms_up(void) { return forms_screen_shown(); }

void second_read_forms(void) {
	const FormsRun *r = forms_screen_run();
	if (!r) return;
	S2.forms = *r;
	forms_screen_cursor(&S2.forms_cross, &S2.forms_soul);
}

/* the five as CROSSSELECT will list them, in its order, each with its weakness, from (x, y): the y under them */
static int five_rows(int x, int y, int w) {
	text_draw(x, y, forms_word(FT_FIVE), PET_GOLD, TEXT_LEFT);
	y += SECOND_LINE_H + 2;
	for (int i = 0; i < S2.forms.n_crosses; ++i)
		if (S2.forms.active >> S2.forms.crosses[i].cross & 1) {
			second_row(x, y, w, S2.forms.crosses[i].name, S2.forms.crosses[i].weak ? S2.forms.crosses[i].weak : "");
			y += SECOND_ROW_H;
		}
	return y;
}

/* A display with the room: the Cross's Navi by face (a Soul's have none in
 * BN6: MegaMan's), what it is beside it, the five under it */
static void forms_large(SDL_Rect b) {
	int x = b.x + 6, y = b.y + 6, w = b.w - 12, face = FACE_NONE;
	char s[160] = "";
	const char *name = forms_word(FT_NONE);
	if (S2.forms_soul >= 0 && S2.forms_soul < S2.forms.n_souls) {
		const FormsSoul *so = &S2.forms.souls[S2.forms_soul];
		name = so->name;
		forms_soul_words(s, sizeof s, so);
	} else if (S2.forms_cross >= 0 && S2.forms_cross < S2.forms.n_crosses) {
		const FormsCross *c = &S2.forms.crosses[S2.forms_cross];
		name = c->name;
		face = run_cross_custom(c->cross + 1) ? FACE_NONE : guardian_face(c->cross + 1);
		snprintf(s, sizeof s, "%s %s%s%s", forms_word(FT_WEAK), c->weak ? c->weak : "", c->strong ? "|" : "", c->strong ? c->strong : "");
	} else if (S2.forms.n_crosses + S2.forms.n_souls) name = "MegaMan";
	else {
		snprintf(s, sizeof s, "%s", name);
		name = "MegaMan";
	}
	const char *under = strchr(s, '|');
	second_face_card_large(face == FACE_NONE ? FACE_MEGAMAN : face, name, S2.forms_soul >= 0 && under ? under + 1 : s, x, y, w);
	if (S2.forms.n_crosses) five_rows(x, y + SECOND_LARGE_H + 10, w);
}

/* The forms screen's: the Cross under its cursor (its weakness, what it
 * does more) and CROSSSELECT's five as they stand; or the Soul (its kind,
 * the chip it takes) */
void second_forms_draw(SDL_Rect b) {
	fill_rect(b.x, b.y, b.w, b.h, PET_NAVY);
	if (second_large(b)) {
		forms_large(b);
		return;
	}
	int x = b.x + 6, y = b.y + 6, w = b.w - 12;
	char s[160];
	if (S2.forms_soul >= 0 && S2.forms_soul < S2.forms.n_souls) {
		const FormsSoul *so = &S2.forms.souls[S2.forms_soul];
		text_draw(x, y, so->name, PET_GOLD, TEXT_LEFT);
		second_row(x, y + SECOND_LINE_H + 4, w, forms_word(FT_KIND), so->kind);
		forms_soul_words(s, sizeof s, so);
		second_wrapped(strchr(s, '|') ? strchr(s, '|') + 1 : s, x, y + SECOND_LINE_H + 4 + SECOND_ROW_H + 4, w, 3, PET_WHITE);
		return;
	}
	if (S2.forms_cross >= 0 && S2.forms_cross < S2.forms.n_crosses) {
		const FormsCross *c = &S2.forms.crosses[S2.forms_cross];
		text_draw(x, y, c->name, PET_GOLD, TEXT_LEFT);
		y += SECOND_LINE_H + 4;
		second_row(x, y, w, forms_word(FT_WEAK), c->weak ? c->weak : "");
		y += SECOND_ROW_H + 2;
		if (c->strong) y = second_wrapped(c->strong, x, y, w, 2, PET_WHITE) + 6;
		y += 6;
	}
	if (S2.forms.n_crosses) five_rows(x, y, w);
	else second_wrapped(forms_word(FT_NONE), x, y, w, 2, PET_WHITE);
}
