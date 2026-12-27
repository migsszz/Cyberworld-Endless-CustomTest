/* second_shop.h. BN6's shops list their stock with prices and, on R, a
 * line of text; its traders say what they take. Here the entry under the
 * shop's cursor is a card (a chip's picture and text, a program's shape
 * and what it does, an item's name) with what the run holds of it: the
 * copies in the folder and the Pack, a program's on the board. A trader
 * says what it takes and gives, and how many chips the Pack holds. */
#include "second_shop.h"

#include "chip_entry.h"

#include "bn6.h"
#include "chip_power.h"
#include "second_card.h"
#include "second_folder.h"
#include "second_frame.h"
#include "second_state.h"
#include "second_text.h"

/* a program's card: its shape, name, kind and what it does */
static int program(int x, int y, int w) {
	second_program_shape(&S2.sh_shape, x, y);
	int tx = x + SECOND_SHAPE_W + 10;
	text_draw_scaled(tx, y, S2.sh_name, PET_GOLD, TEXT_LEFT, 2);
	text_draw(tx, y + 28, S2.sh_shape.kind == NAVI_PLUS ? "Plus part" : "Program part", PET_WHITE, TEXT_LEFT);
	second_wrapped(second_program_does(S2.sh_id / 4), tx, y + 28 + SECOND_LINE_H, x + w - tx, 2, PET_CYAN_HI);
	return y + SECOND_SHAPE_W;
}

/* what the run holds of the entry, a row each from (x, y): the y under them */
static int held_rows(int x, int y, int w) {
	SecondRow r[2];
	int n = second_held_rows(r, 2, &S2);
	for (int i = 0; i < n; ++i) second_row(x, y + i * SECOND_ROW_H, w, r[i].name, r[i].value);
	return y + n * SECOND_ROW_H;
}

/* A display with the room (second_large): the entry larger, what the run
 * holds of it beside it, and under them what it would join: a chip the
 * folder, a program the board */
static void large(SDL_Rect b) {
	int x = b.x + 6, y = b.y + 6, w = b.w - 12;
	if (S2.sh_kind == BN6_SHOP_KIND_CHIP) {
		uint16_t e = chip_entry((unsigned)S2.sh_id, (unsigned)S2.sh_code);
		char code[2] = { (char)(S2.sh_code >= 26 ? '*' : 'A' + S2.sh_code), 0 }, power[16];
		chip_power_words((int)chip_entry_id(e), power, sizeof power);
		int tx = x + SECOND_LARGE_W + 10, at = second_chip_card_large((int)chip_entry_id(e), code, power, x, y, w) + 6;
		held_rows(tx, at, x + w - tx);
		second_folder_makeup(x, y + SECOND_LARGE_H + 10, x + w, S2.sh_code);
	} else if (S2.sh_kind == BN6_SHOP_KIND_PROGRAM) {
		int tx = x + SECOND_SHAPE_LARGE_W + 10, tw = x + w - tx;
		second_program_shape_large(&S2.sh_shape, x, y);
		text_draw_scaled(tx, y, S2.sh_name, PET_GOLD, TEXT_LEFT, 2);
		text_draw(tx, y + 28, S2.sh_shape.kind == NAVI_PLUS ? "Plus part" : "Program part", PET_WHITE, TEXT_LEFT);
		second_wrapped(second_program_does(S2.sh_id / 4), tx, y + 28 + SECOND_LINE_H, tw, 3, PET_CYAN_HI);
		held_rows(tx, y + 32 + 4 * SECOND_LINE_H, tw);
		second_board_list(x, y + SECOND_SHAPE_LARGE_W + 10, w, b.y + b.h);
	} else {
		text_draw_scaled(x, y, S2.sh_name, PET_GOLD, TEXT_LEFT, 2);
		held_rows(x, second_wrapped(second_item_does(S2.sh_id), x, y + 32, w, 3, PET_CYAN_HI) + 6, w);
	}
}

void second_shop_draw(SDL_Rect b) {
	fill_rect(b.x, b.y, b.w, b.h, PET_NAVY);
	int x = b.x + 6, y = b.y + 6, w = b.w - 12;
	if (!S2.sh_kind) return;
	if (second_large(b)) {
		large(b);
		return;
	}
	if (S2.sh_kind == BN6_SHOP_KIND_CHIP) {
		second_chip_card(chip_entry((unsigned)S2.sh_id, (unsigned)S2.sh_code), x, y, w);
		y += SECOND_CARD_H;
	} else if (S2.sh_kind == BN6_SHOP_KIND_PROGRAM) y = program(x, y, w);
	else {
		text_draw_scaled(x, y, S2.sh_name, PET_GOLD, TEXT_LEFT, 2);
		y = second_wrapped(second_item_does(S2.sh_id), x, y + 30, w, 2, PET_CYAN_HI);
	}
	char held[80];
	second_held_lines(&S2, held, sizeof held);
	second_wrapped(held, x, y + 8, w, 2, PET_WHITE);
}

void second_trader_draw(SDL_Rect b) {
	fill_rect(b.x, b.y, b.w, b.h, PET_NAVY);
	int x = b.x + 6, y = b.y + 6;
	if (S2.trader < 0) return;
	text_draw_scaled(x, y, second_trader_name(S2.trader), PET_GOLD, TEXT_LEFT, 2);
	char lines[120];
	second_trader_lines(S2.trader, S2.pack_chips, lines, sizeof lines);
	y = second_wrapped(lines, x, y + 32, b.w - 12, 4, PET_WHITE);
	/* (what it gives is new to the Library: how much of it is there) */
	if (second_large(b)) second_library_bars(x, y + 14, b.w - 12, true);
}
