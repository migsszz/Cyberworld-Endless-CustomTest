/* second_battle.h. BN6's Custom screen shows the chip under the cursor as
 * a small card (its picture, code, element and power) and lists the
 * enemies' names; the field shows their HP under them. Here the card is
 * large, as the DS games' chip pictures are, with its text from the
 * Library, and the chips picked under it; CROSSSELECT's Cross and the
 * Beast Out emblem get cards of their own (what BN6's tutorials told of
 * them), UNITE in the emblem's place and ColonelSoul's button theirs
 * (BN5's Souls, issue #82), and OK the picks in order. While MegaMan
 * fights: the chips he holds in their order (the top screen names the next
 * alone), his Cross or Soul, Beast Out and Full Synchro, what he knows of a guardian, and each enemy
 * by name with its HP. Nothing BN6 keeps from the player: not the
 * folder's draw, not an enemy's next move. */
#include "second_battle.h"

#include "bn6_custom.h"
#include "bn6_faces.h"
#include "chip_entry.h"

#include <stdio.h>
#include <string.h>

#include "chip_power.h"
#include "data.h"
#include "guardians.h"
#include "powers.h"
#include "second_art.h"
#include "second_card.h"
#include "second_frame.h"
#include "second_home.h"
#include "second_state.h"
#include "second_text.h"

#define ROW_H     18                     /* a chip's line */
#define FOE_H     16                     /* an enemy's line */
#define CODE_W    140                    /* the least width a chip's line has its code in */
#define TEXT_LINES 5                     /* the text beside BN6's window: the picks under it stand still from chip to chip */

/* A card of words alone: its name twice as large, its lines under it */
static void card_words(const char *name, const char *lines, int x, int y, int w) {
	text_draw_scaled(x + 2, y + 2, name, PET_GOLD, TEXT_LEFT, 2);
	second_wrapped(lines, x + 2, y + 34, w - 4, 5, PET_WHITE);
}

/* a chip's power as the HUD writes it, with what Atk+ chips add ("80",
 * "80+10"); empty for none */
static void power_text(char *s, size_t n, int power, int bonus) {
	if (power <= 0) *s = 0;
	else if (bonus > 0) snprintf(s, n, "%d+%d", power, bonus);
	else snprintf(s, n, "%d", power);
}

/* a chip's line at (r.x, r.y), r.w wide: its icon, name, `code` where
 * known (0 none) and `power` */
static void chip_row(uint16_t chip, char code, const char *power, SDL_Rect r, SDL_Color c) {
	ChipInfo ci;
	chip_info(chip, &ci);
	fill_rect(r.x, r.y, 18, 18, PET_SLOT_EDGE);
	second_chip_icon(chip, r.x + 1, r.y + 1);
	text_draw(r.x + 24, r.y + 3, ci.name, c, TEXT_LEFT);
	if (code && r.w >= CODE_W) {
		char s[2] = { code, 0 };
		text_draw(r.x + r.w - 64, r.y + 3, s, c, TEXT_LEFT);
	}
	text_draw(r.x + r.w, r.y + 3, power, c, TEXT_RIGHT);
}

static char code_of(uint16_t e) { return chip_entry_code(e) >= 26 ? '*' : (char)('A' + chip_entry_code(e)); }

/* The chips picked, a line each in their order */
static void card_picks(int x, int y, int w) {
	if (!S2.npicks) return;
	text_draw(x, y, "Picked", PET_GOLD, TEXT_LEFT);
	for (int k = 0; k < S2.npicks; ++k) {
		uint16_t e = S2.hand[S2.picks[k]];
		char power[16];
		chip_power_words((int)chip_entry_id(e), power, sizeof power);
		chip_row((int)chip_entry_id(e), code_of(e), power, (SDL_Rect){ x, y + 16 + k * ROW_H, w, ROW_H }, PET_WHITE);
	}
}

/* the chips picked so far, their icons in a row */
static void picks_row(int x, int y) {
	if (!S2.npicks) return;
	text_draw(x, y + 3, "Picked", PET_GOLD, TEXT_LEFT);
	x += text_width("Picked") + 8;
	for (int k = 0; k < S2.npicks; ++k, x += 22) {
		fill_rect(x, y, 18, 18, PET_SLOT_EDGE);
		second_chip_icon((int)chip_entry_id(S2.hand[S2.picks[k]]), x + 1, y + 1);
	}
}

/* The Custom screen: its card, and the picks under it */
static void custom(int x, int y, int w) {
	char lines[200];
	switch (S2.card) {
	case CARD_CHIP: second_chip_card(S2.hand[S2.cursor], x, y, w); break;
	case CARD_CROSS:
		second_cross_lines(S2.cross_under, lines, sizeof lines);
		card_words(powers_cross_name(S2.cross_under), lines, x, y, w);
		break;
	case CARD_BEAST:
		second_beast_lines(S2.beast_turns, lines, sizeof lines);
		card_words("Beast Out", lines, x, y, w);
		break;
	case CARD_UNITE: {
		char name[16];
		second_unite_lines(&S2, name, sizeof name, lines, sizeof lines);
		card_words(name, lines, x, y, w);
		break;
	}
	case CARD_BUTTON:
		second_button_lines(&S2, lines, sizeof lines);
		card_words("Chip button", lines, x, y, w);
		break;
	case CARD_PICKS: card_picks(x, y, w); return;
	}
	picks_row(x, y + SECOND_CARD_H + 6);
}

/* MegaMan's hand while he fights: the turn's chips in their order, each
 * with its power as it will hit, the used ones dim and the next lit: the
 * y under it */
static int hand(int x, int y, int w) {
	if (S2.nqueue == 0) return y;
	text_draw(x, y, "Hand", PET_GOLD, TEXT_LEFT);
	y += 16;
	for (int k = 0; k < S2.nqueue; ++k, y += ROW_H) {
		char power[16];
		power_text(power, sizeof power, S2.queue_power[k], S2.queue_bonus[k]);
		chip_row((int)chip_entry_id(S2.queue[k]), 0, power, (SDL_Rect){ x, y, w, ROW_H },
			k < S2.queue_at ? PET_DIM : k == S2.queue_at ? PET_GOLD : PET_WHITE);
	}
	return y;
}

/* His Cross or Soul, Beast Out, Full Synchro: a name and a line each; the y under */
static int megaman(int x, int y) {
	SecondStateLine s[3];
	int n = second_state_lines(&S2, s, 3);
	for (int i = 0; i < n; ++i, y += 2 * SECOND_LINE_H + 4) {
		text_draw(x, y, s[i].name, PET_GOLD, TEXT_LEFT);
		text_draw(x, y + SECOND_LINE_H, s[i].line, PET_WHITE, TEXT_LEFT);
	}
	return y;
}

/* What MegaMan knows of the guardian, from `y` down to `bottom`: his
 * boxes, those whole ones that fit; the y under them */
static int tip(int x, int y, int w, int bottom) {
	if (!S2.tip || y + 2 * SECOND_LINE_H > bottom) return y;
	text_draw(x, y, "MegaMan knows", PET_GOLD, TEXT_LEFT);
	y += SECOND_LINE_H + 2;
	char box[SECOND_WRAP * 3], lines[6][SECOND_WRAP];
	for (const char *p = S2.tip; *p;) {
		size_t k = strcspn(p, "|");
		const char *t = k > 3 && p[0] == '@' && p[2] == ' ' ? p + 3 : p;
		snprintf(box, sizeof box, "%.*s", (int)(p + k - t), t);
		p += k + (p[k] == '|');
		int n = second_wrap(box, w, lines, 6);
		if (y + n * SECOND_LINE_H > bottom) break;
		for (int i = 0; i < n; ++i, y += SECOND_LINE_H) text_draw(x, y, lines[i], PET_WHITE, TEXT_LEFT);
	}
	return y;
}

/* one enemy's slot, `w` wide and `h` tall from (x, y): its name and HP (a
 * Navi's element before his name, as the guardian's card told it), and
 * under them how much of it is left */
static void foe(int i, int x, int y, int w, int h) {
	int most = S2.foe[i].max_hp, left = S2.foe[i].hp, el = S2.foe[i].element, bar = h > FOE_H + 2 ? 3 : 1;
	bool low = left * 4 <= most, tall = h >= 2 * TEXT_H + 6;
	second_slot(x, y, w, h);
	if (most > 0) fill_rect(x + 1, y + h - 1 - bar, (w - 2) * SDL_min(left, most) / most, bar, low ? PET_GOLD : PET_LINE);
	char name[ROM_NAME], hp[16];
	enemy_name(S2.foe[i].name, name, sizeof name);
	snprintf(hp, sizeof hp, "%d", left);
	text_draw_scaled(x + w - 4, y + (tall ? 2 : (h - bar - FOE_H + 1) / 2 + 2), hp, low ? PET_GOLD : PET_WHITE, TEXT_RIGHT, tall ? 2 : 1);
	y += (h - bar - FOE_H + 1) / 2;
	/* (BN6's elements 1-4, Heat to Wood: its icons' 0-3) */
	if (S2.foe[i].name > 0xFF && el >= 1 && el <= 4) {
		second_element_icon(el - 1, x + 2, y);
		x += 18;
	}
	text_draw(x + 4, y + 2, name, PET_WHITE, TEXT_LEFT);
}

int second_battle_foes(SDL_Rect b, int across) {
	int rows = (S2.nfoes + across - 1) / across, col = b.w / across, y0 = b.y + b.h - rows * (FOE_H + 2);
	for (int i = 0; i < S2.nfoes; ++i) foe(i, b.x + (i % across) * col, y0 + (i / across) * (FOE_H + 2), col - (across > 1 ? 2 : 0), FOE_H);
	return y0;
}

/* What BN6's cursor is on, in words: `name` empty for a chip, whose window has it */
static void under_cursor(char *name, size_t nn, char *lines, size_t n) {
	*name = *lines = 0;
	switch (S2.card) {
	case CARD_CHIP: chip_desc((int)chip_entry_id(S2.hand[S2.cursor]), lines, n); break;
	case CARD_CROSS:
		snprintf(name, nn, "%s", powers_cross_name(S2.cross_under));
		second_cross_lines(S2.cross_under, lines, n);
		break;
	case CARD_BEAST:
		snprintf(name, nn, "Beast Out");
		second_beast_lines(S2.beast_turns, lines, n);
		break;
	case CARD_UNITE: second_unite_lines(&S2, name, nn, lines, n); break;
	case CARD_BUTTON:
		snprintf(name, nn, "Chip button");
		second_button_lines(&S2, lines, n);
		break;
	case CARD_PICKS: break;
	}
}

void second_battle_side(SDL_Rect b) {
	char name[ROM_NAME], lines[200];
	int y = b.y, bottom = b.y + b.h, rows = 16 + BN6_CUSTOM_PICKS_MOST * ROW_H;
	under_cursor(name, sizeof name, lines, sizeof lines);
	if (*name) text_draw(b.x, y, name, PET_GOLD, TEXT_LEFT);
	second_wrapped(lines, b.x, y + (*name ? SECOND_LINE_H + 1 : 0), b.w, TEXT_LINES - (*name != 0), PET_WHITE);
	y += TEXT_LINES * SECOND_LINE_H + 6;
	if (y + rows <= bottom) {
		card_picks(b.x, y, b.w);
		y += rows + 6;
	} else {
		picks_row(b.x, y);
		y += ROW_H + 6;
	}
	if (y + 2 * SECOND_LINE_H <= bottom) y = megaman(b.x, y);
	tip(b.x, y + 4, b.w, bottom);
}

/* whose face stands for what the cursor is on: the Cross's Navi, the
 * Soul's, MegaMan as the Cybeast; else his own */
static int face_under(void) {
	int face = FACE_NONE;
	if (S2.custom && S2.card == CARD_CROSS) face = guardian_face(S2.cross_under);
	else if (S2.custom && S2.card == CARD_UNITE && S2.unite_soul >= BN5_NAVI_COLONEL && S2.unite_soul <= BN5_NAVI_TOADMAN)
		face = guardian_face(guardian_of_older(S2.unite_soul));
	else if (S2.custom ? S2.card == CARD_BEAST : S2.form == BN6_FORM_BEAST || (S2.form > BN6_FORM_CROSS_BEAST && S2.form <= BN6_FORM_BEAST_OVER)) face = FACE_BEAST;
	return face == FACE_NONE ? FACE_MEGAMAN : face;
}

/* The large card: the chip under the Custom screen's cursor, the first of
 * the picks on OK, the next in hand as he fights; else a Cross, the emblem,
 * the button; else MegaMan and his buster. The y under its words. */
static int large_card(int x, int y, int w) {
	char power[16], name[ROM_NAME] = "", lines[200] = "";
	bool ok = S2.card == CARD_PICKS && S2.npicks;
	if (S2.custom && (S2.card == CARD_CHIP || ok)) {
		uint16_t e = S2.hand[ok ? S2.picks[0] : S2.cursor];
		char code[2] = { code_of(e), 0 };
		chip_power_words((int)chip_entry_id(e), power, sizeof power);
		return second_chip_card_large((int)chip_entry_id(e), code, power, x, y, w);
	}
	if (!S2.custom && S2.queue_at < S2.nqueue) {
		power_text(power, sizeof power, S2.queue_power[S2.queue_at], S2.queue_bonus[S2.queue_at]);
		return second_chip_card_large((int)chip_entry_id(S2.queue[S2.queue_at]), "", power, x, y, w);
	}
	if (S2.custom) under_cursor(name, sizeof name, lines, sizeof lines);
	return second_face_card_large(face_under(), *name ? name : "MegaMan", *name ? lines : second_no_chip(S2.nqueue), x, y, w);
}

/* His buster's levels at the foot of the column, side by side, or one
 * under another where it is too narrow for that; none where the words
 * above, to `top`, leave them no room */
static void buster(int x, int w, int top, int bottom) {
	SecondRow r[3];
	int n = second_buster(r, 3, &S2), across = w >= 190 ? 3 : 1, rows = (n + across - 1) / across, col = (w + 2) / across;
	if (top + rows * SECOND_ROW_H > bottom) return;
	for (int i = 0; i < n; ++i)
		second_row(x + i % across * col, bottom + 2 - (rows - i / across) * SECOND_ROW_H, col - 2, r[i].name, r[i].value);
}

/* The enemies one to a line in `b`, as tall as their number lets them be;
 * under them a guardian's face, where he has one, with his title */
static void foes_column(SDL_Rect b) {
	int step = S2.nfoes ? SDL_min(FOE_H + 18, b.h / S2.nfoes) : 0, y = b.y + S2.nfoes * step + 4, room = b.y + b.h - y;
	for (int i = 0; i < S2.nfoes; ++i) foe(i, b.x, b.y + i * step, b.w, step - 2);
	int face = S2.guardian && S2.nfoes ? guardian_face(S2.guardian) : FACE_NONE, z = room >= SECOND_FACE_H ? 2 : 1;
	if (face == FACE_NONE || room < 54) return;
	second_slot(b.x, y, 40 * z + 6, 48 * z + 6);
	second_mugshot_at(face, b.x + 20 * z + 3, y + 24 * z + 3, z);
	second_wrapped(guardian(S2.guardian)->epithet, b.x + 40 * z + 14, y + 2, b.w - 40 * z - 14, 4, PET_CYAN_HI);
}

/* The picks' places not taken yet */
static void open_places(int x, int y) {
	text_draw(x, y, "Picked", PET_GOLD, TEXT_LEFT);
	for (int k = S2.npicks; k < BN6_CUSTOM_PICKS_MOST; ++k) {
		fill_rect(x, y + 16 + k * ROW_H, 18, 17, PET_SLOT_EDGE);
		fill_rect(x + 1, y + 17 + k * ROW_H, 16, 15, PET_SLOT);
	}
}

/* A display with the room (second_large): the card's picture, the enemies
 * under it; beside it the card's words, the picks or his hand under them,
 * then MegaMan's state, what he knows of a guardian or the request held,
 * as far down as they fit, and at the foot his buster where they leave it
 * the room */
static void large(SDL_Rect b) {
	int x = b.x + 6, y = b.y + 6, tx = x + SECOND_LARGE_W + 10, w = b.w - 12, tw = x + w - tx, bottom = b.y + b.h - 4;
	int under = y + SECOND_LARGE_H + 6, at = large_card(x, y, w) + 4;
	foes_column((SDL_Rect){ x, under, SECOND_LARGE_W, bottom - under });
	if (S2.custom) {
		open_places(tx, at);
		card_picks(tx, at, tw);
		at += 16 + BN6_CUSTOM_PICKS_MOST * ROW_H;
	} else at = hand(tx, at, tw);
	at += 6;
	if (at + 2 * SECOND_LINE_H <= bottom) at = megaman(tx, at);
	at = S2.tip ? tip(tx, at, tw, bottom) : second_request(tx, at, tw, bottom);
	buster(tx, tw, at, bottom);
}

void second_battle_draw(SDL_Rect b) {
	fill_rect(b.x, b.y, b.w, b.h, PET_NAVY);
	if (second_large(b)) {
		large(b);
		return;
	}
	int x = b.x + 6, w = b.w - 12, top = second_battle_foes((SDL_Rect){ b.x + 4, b.y, b.w - 8, b.h - 4 }, 2);
	if (S2.custom) {
		custom(x, b.y + 6, w);
		return;
	}
	int half = w / 2;
	int y = hand(x, b.y + 6, half - 8);
	int y2 = megaman(x + half + 4, b.y + 6);
	tip(x, (y > y2 ? y : y2) + 4, w, top - 4);
}
