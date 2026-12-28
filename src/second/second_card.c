/* second_card.h. A chip as BN5 DS frames its pictures, larger (in the
 * Library with the codes it comes in, which BN6's Library leaves out); a
 * NaviCust program as BN6's board draws its blocks. */
#include "second_card.h"

#include <stdio.h>

#include "chip_entry.h"

#include "chip_power.h"
#include "data.h"
#include "second_art.h"
#include "second_frame.h"
#include "second_home.h"
#include "second_state.h"

#define ART_SCALE 2
#define ART_W (56 * ART_SCALE)   /* a card's picture */
#define ART_H (48 * ART_SCALE)

/* Chip `chip`'s picture from (x, y), `scale` times its size, or its icon
 * in the middle where BN6 has none: a Program Advance in hand */
static void picture(int chip, int x, int y, int scale) {
	if (second_chip_pictured(chip)) {
		second_chip_art(chip, x, y, scale);
		return;
	}
	int w = 56 * scale, h = 48 * scale, icon = 16 * (scale + 1);
	fill_rect(x, y, w, h, PET_SLOT);
	second_chip_icon_large(chip, x + (w - icon) / 2, y + (h - icon) / 2, scale + 1);
}

/* Chip `chip` (its record `ci`) as a card from (x, y), w wide, `codes` in
 * gold beside its element: the code of a folder's entry, or those it
 * comes in */
static void card(int chip, const ChipInfo *ci, const char *codes, int x, int y, int w) {
	fill_rect(x, y, ART_W + 4, SECOND_CARD_H, PET_SLOT_EDGE);
	picture(chip, x + 2, y + 2, ART_SCALE);
	int tx = x + ART_W + 12;
	text_draw(tx, y + 2, ci->name, PET_WHITE, TEXT_LEFT);
	text_draw_scaled(tx, y + 18, codes, PET_GOLD, TEXT_LEFT, 2);
	/* (one code's element where it always stood, several codes' after them, none's in their place) */
	second_element_icon(second_chip_element(chip), tx + (!codes[0] ? 0 : codes[1] ? 2 * text_width(codes) + 8 : 24), y + 22);
	char power[16];
	chip_power_words(chip, power, sizeof power);
	text_draw_scaled(x + w - 4, y + 18, power, PET_WHITE, TEXT_RIGHT, 2);
	char desc[160];
	chip_desc(chip, desc, sizeof desc);
	second_wrapped(desc, tx, y + 52, x + w - tx - 4, 3, PET_WHITE);
}

char second_code(uint16_t e) {
	unsigned code = chip_entry_code(e);
	return code < 26 ? (char)('A' + code) : code == 26 ? '*' : 0;
}

void second_chip_card(uint16_t e, int x, int y, int w) {
	ChipInfo ci;
	char code[2] = { second_code(e), 0 };
	chip_info((int)chip_entry_id(e), &ci);
	card((int)chip_entry_id(e), &ci, code, x, y, w);
}

SDL_Color second_rank_colour(int rank) {
	static const SDL_Color c[4] = { { 165, 189, 214, 255 }, { 66, 140, 239, 255 }, { 231, 66, 57, 255 }, { 165, 82, 222, 255 } };
	return c[rank];
}

#define LARGE_CODE_Y 28   /* the codes' line under the name */
#define LARGE_TEXT_Y 57   /* ... the text, three lines of it at the most */
#define LARGE_LINES  3

/* the words beside a large picture: the y under them */
static int large_text(const char *text, int x, int y, int w) {
	second_wrapped(text, x + SECOND_LARGE_W + 10, y + LARGE_TEXT_Y, w - SECOND_LARGE_W - 10, LARGE_LINES, PET_WHITE);
	return y + LARGE_TEXT_Y + LARGE_LINES * SECOND_LINE_H;
}

int second_chip_card_large(int chip, const char *codes, const char *power, int x, int y, int w) {
	ChipInfo ci;
	char desc[160];
	int tx = x + SECOND_LARGE_W + 10;
	chip_info(chip, &ci);
	fill_rect(x, y, SECOND_LARGE_W, SECOND_LARGE_H, second_rank_colour(second_chip_rank(chip)));
	picture(chip, x + 2, y + 2, 3);
	text_draw_scaled(tx, y, ci.name, PET_WHITE, TEXT_LEFT, 2);
	text_draw_scaled(tx, y + LARGE_CODE_Y, codes, PET_GOLD, TEXT_LEFT, 2);
	second_element_icon(second_chip_element(chip), tx + (*codes ? 2 * text_width(codes) + 8 : 0), y + LARGE_CODE_Y + 4);
	text_draw_scaled(x + w, y + LARGE_CODE_Y, power, PET_WHITE, TEXT_RIGHT, 2);
	chip_desc(chip, desc, sizeof desc);
	return large_text(desc, x, y, w);
}

int second_face_card_large(int face, const char *name, const char *lines, int x, int y, int w) {
	second_slot(x, y, SECOND_LARGE_W, SECOND_LARGE_H);
	second_mugshot_at(face, x + SECOND_LARGE_W / 2, y + SECOND_LARGE_H / 2, 3);
	text_draw_scaled(x + SECOND_LARGE_W + 10, y, name, PET_GOLD, TEXT_LEFT, 2);
	second_wrapped(lines, x + SECOND_LARGE_W + 10, y + LARGE_CODE_Y, w - SECOND_LARGE_W - 10, 6, PET_WHITE);
	return y + LARGE_TEXT_Y + LARGE_LINES * SECOND_LINE_H;
}

int second_library_card_large(int chip, int x, int y, int w) {
	if (chip) {
		ChipInfo ci;
		char power[16];
		chip_info(chip, &ci);
		chip_power_words(chip, power, sizeof power);
		return second_chip_card_large(chip, ci.codes, power, x, y, w);
	}
	fill_rect(x, y, SECOND_LARGE_W, SECOND_LARGE_H, PET_SLOT_EDGE);
	fill_rect(x + 2, y + 2, SECOND_LARGE_W - 4, SECOND_LARGE_H - 4, PET_SLOT);
	text_draw_scaled(x + SECOND_LARGE_W + 10, y, "??", PET_WHITE, TEXT_LEFT, 2);
	return large_text("", x, y, w);
}

void second_library_card(int chip, int x, int y, int w) {
	if (chip) {
		ChipInfo ci;
		chip_info(chip, &ci);
		card(chip, &ci, ci.codes, x, y, w);
		return;
	}
	/* (a number never seen: BN6's own "??", its card blank) */
	fill_rect(x, y, ART_W + 4, SECOND_CARD_H, PET_SLOT_EDGE);
	fill_rect(x + 2, y + 2, ART_W, ART_H, PET_SLOT);
	text_draw(x + ART_W + 12, y + 2, "??", PET_WHITE, TEXT_LEFT);
}

/* BN6's program colours 1-6 as its blocks draw them, a face and its
 * shade: measured from the NaviCustomizer's preview of a program of each
 * colour (white, yellow, pink, red, blue, green) */
static const SDL_Color face[7] = { { 0, 0, 0, 255 }, { 255, 255, 255, 255 }, { 239, 247, 0, 255 },
	{ 255, 148, 231, 255 }, { 231, 0, 0, 255 }, { 16, 99, 255, 255 }, { 0, 239, 16, 255 } };
static const SDL_Color shade[7] = { { 0, 0, 0, 255 }, { 206, 206, 214, 255 }, { 214, 198, 0, 255 },
	{ 214, 99, 165, 255 }, { 189, 0, 0, 255 }, { 0, 57, 214, 255 }, { 0, 189, 8, 255 } };

void second_program_shape(const NaviShape *s, int x, int y) {
	int c = s->color >= 1 && s->color <= 6 ? s->color : 0;
	fill_rect(x, y, SECOND_SHAPE_W, SECOND_SHAPE_W, PET_SLOT_EDGE);
	for (int r = 0; r < 7; ++r)
		for (int k = 0; k < 7; ++k) {
			int bx = x + 2 + k * SECOND_SHAPE_CELL, by = y + 2 + r * SECOND_SHAPE_CELL;
			if (!s->cell[r][k] || !c) {
				fill_rect(bx, by, SECOND_SHAPE_CELL - 1, SECOND_SHAPE_CELL - 1, PET_SLOT);
				continue;
			}
			fill_rect(bx, by, SECOND_SHAPE_CELL, SECOND_SHAPE_CELL, shade[c]);
			fill_rect(bx, by, SECOND_SHAPE_CELL - 1, SECOND_SHAPE_CELL - 1, face[c]);
		}
}


void second_program_shape_large(const NaviShape *s, int x, int y) {
	gfx_magnify(2, x, y);
	second_program_shape(s, x, y);
	gfx_magnify(1, 0, 0);
}

int second_rows_two(const SecondRow *r, int n, int x, int y, int w) {
	int half = (w - 4) / 2;
	for (int i = 0; i < n; ++i) second_row(x + i % 2 * (half + 4), y + i / 2 * SECOND_ROW_H, half, r[i].name, r[i].value);
	return y + (n + 1) / 2 * SECOND_ROW_H;
}

int second_library_bars(int x, int y, int w, bool run) {
	SecondRow r[5];
	int n = second_library(r, 5);
	for (int i = 0; i < n; ++i, y += SECOND_ROW_H + 3) {
		int held, of;
		bool page = sscanf(r[i].value, "%d/%d", &held, &of) == 2 && of > 0;
		if (!page && !run) break;
		second_row(x, y, w, r[i].name, r[i].value);
		if (!page) continue;
		fill_rect(x, y + SECOND_ROW_H - 2, w, 2, PET_SLOT_EDGE);
		fill_rect(x, y + SECOND_ROW_H - 2, w * held / of, 2, PET_LINE);
	}
	return y;
}

int second_board_list(int x, int y, int w, int bottom) {
	text_draw(x, y, "On the board", PET_GOLD, TEXT_LEFT);
	y += SECOND_LINE_H + 3;
	/* (three to a line, up to five where a full board would run past `bottom`) */
	int across = 3;
	while (across < 5 && y + (S2.nc_nboard + across - 1) / across * (SECOND_LINE_H + 3) > bottom) ++across;
	if (!S2.nc_nboard) {
		text_draw(x, y, "No programs", PET_WHITE, TEXT_LEFT);
		return y + SECOND_LINE_H + 3;
	}
	for (int i = 0; i < S2.nc_nboard; ++i) {
		int cx = x + i % across * (w / across), cy = y + i / across * (SECOND_LINE_H + 3);
		second_color_swatch(S2.nc_board[i].color, cx, cy + 1, SECOND_SHAPE_CELL);
		text_draw(cx + SECOND_SHAPE_CELL + 6, cy, S2.nc_board[i].name, PET_WHITE, TEXT_LEFT);
	}
	return y + (S2.nc_nboard + across - 1) / across * (SECOND_LINE_H + 3);
}

void second_color_swatch(int color, int x, int y, int size) {
	int c = color >= 1 && color <= 6 ? color : 0;
	fill_rect(x, y, size + 1, size + 1, shade[c]);
	fill_rect(x, y, size, size, face[c]);
}
