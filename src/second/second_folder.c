/* second_folder.h. BN6's editor shows the chip under the cursor on the top
 * screen, its picture, code, element and text; this shows the whole: the
 * folder's thirty chips as their icons, each framed by its rank as BN5 DS
 * frames them (grey, blue Mega, red Giga, purple Dark) and marked where it
 * is the Regular chip or a TagChip, the cursor's among them; then the
 * folder's makeup: its codes (the Custom screen deals by code), its
 * elements, its Megas and Gigas against the folder's limits; then the
 * pack, a page of it. The folder stands over the pack as on BN5 DS's
 * touch screen, and a finger takes and carries chips on it as there
 * (second_folder_touch.c). */
#include "second_folder.h"

#include "chip_entry.h"

#include <stdio.h>

#include "pet_look.h"
#include "second_art.h"
#include "second_card.h"
#include "second_frame.h"
#include "second_state.h"

#define LINE_H  16   /* a line of the makeup */

/* The panel's parts from the top: the folder's name with its Megas and
 * Gigas, its chips, its codes, its elements, the pack's name with its
 * page, its chips */
#define TOP_H      1
#define NAME_H     15
#define RULE_H     3    /* the rule over a part, and the room under it */
#define CODES_H    LINE_H
#define ELEMENTS_H (LINE_H + 2)
#define ARROW_W    48   /* where a tap turns the page: an arrow's, as wide and from the makeup down as a finger needs, */
#define ARROW_X    20   /* ... and the arrow itself from the page's middle */
#define GAP_MOST   10

/* how high they stand, the makeup in `lines` lines and the pack in `rows` rows */
static int height(const FolderPlaces *p, int folder_h, int lines, int rows) {
	int makeup = lines ? RULE_H + CODES_H + (lines > 1 ? ELEMENTS_H : 0) : 0;
	return TOP_H + NAME_H + folder_h + makeup + RULE_H + NAME_H + rows * p->ch;
}

/* Two rows of the pack come first, then the codes, the elements and the
 * frame's strip: the first of these that fits. The Retroid Pocket Duo's
 * goes without its strip and the elements */
static const struct { bool bare; int lines, rows; } fits[] = {
	{ false, 2, 2 }, { false, 1, 2 }, { true, 2, 2 }, { true, 1, 2 }, { false, 2, 1 }, { false, 1, 1 }, { true, 1, 1 }, { true, 0, 1 },
};

FolderPlaces second_folder_places(int w, int h) {
	SDL_Rect b = second_frame_body(w, h);
	FolderPlaces p = { .z = second_large(b) ? 2 : 1 };
	/* (a display with the room: the chips twice as large, ten to a row, eight on one held upright, fifteen on a wide one) */
	p.cols = p.z == 1 || b.w >= 580 ? 15 : b.w >= 380 ? 10 : 8;
	p.cw = SDL_min((b.w - 4) / p.cols, 18 * p.z + 6);
	p.ch = 18 * p.z + TEXT_H - 1;
	int folder_h = (BN6_FOLDER_ENTRIES + p.cols - 1) / p.cols * p.ch;
	size_t k = 0;
	while (k < SDL_arraysize(fits) - 1 && height(&p, folder_h, fits[k].lines, fits[k].rows) > (fits[k].bare ? second_frame_rest_body(w, h) : b).h) ++k;
	p.bare = fits[k].bare;
	p.lines = fits[k].lines;
	p.body = b = p.bare ? second_frame_rest_body(w, h) : b;
	int spare = b.h - height(&p, folder_h, p.lines, fits[k].rows), most = SECOND_PACK_PAGE / p.cols, x = b.x + (b.w - p.cols * p.cw) / 2;
	p.rows = SDL_min(most, fits[k].rows + SDL_max(0, spare) / p.ch);
	int gap = SDL_clamp((spare - (p.rows - fits[k].rows) * p.ch) / 3, 0, GAP_MOST);
	p.name = b.y + TOP_H + gap / 2;
	p.folder = (SDL_Rect){ x, p.name + NAME_H, p.cols * p.cw, folder_h };
	p.makeup = p.folder.y + folder_h + gap;
	p.pack_name = p.makeup + (p.lines ? RULE_H + CODES_H + (p.lines > 1 ? ELEMENTS_H : 0) + gap : 0) + RULE_H;
	p.pack = (SDL_Rect){ x, p.pack_name + NAME_H, p.cols * p.cw, p.rows * p.ch };
	p.next = (SDL_Rect){ x + p.pack.w - ARROW_W, p.makeup, ARROW_W, p.pack.y - p.makeup };
	p.back = p.next;
	p.back.x -= ARROW_W;
	return p;
}

/* A label in the PET's gold, the x after it */
static int label(int x, int y, const char *s) {
	text_draw(x, y, s, PET_GOLD, TEXT_LEFT);
	return x + text_width(s) + 6;
}

/* a mark in a cell's corner: the Regular chip's red, a TagChip's green */
static void corner(int x, int y, SDL_Color c) {
	fill_rect(x, y, 5, 5, PET_SLOT_EDGE);
	fill_rect(x + 1, y + 1, 3, 3, c);
}

/* How a chip stands in its place: as it is, under the cursor, marked with A
 * (raised out of its slot), gone from it with the finger, or there in its
 * stead, put down by the finger until BN6 has changed the two */
enum { STANDS = 0, CURSOR = 1, HELD = 2, GONE = 4, PUT = 8 };
#define RAISED 3   /* how far a raised chip's frame stands out of its slot, in its picture's pixels */

/* a chip's picture from (x, y), `chip`'s icon in its rank's frame, in `round` where it is under the cursor or held */
static void picture(int x, int y, int chip, const SDL_Color *round, int mark) {
	if (round) {
		fill_rect(x - 1, y - 1, 20, 20, *round);
		fill_rect(x, y, 18, 18, PET_NAVY);
	}
	if (!chip) {
		fill_rect(x + 1, y + 1, 16, 16, PET_SLOT);
		return;
	}
	SDL_Color rc = second_rank_colour(second_chip_rank(chip));
	SDL_Rect frame[4] = { { x, y, 18, 1 }, { x, y + 17, 18, 1 }, { x, y + 1, 1, 16 }, { x + 17, y + 1, 1, 16 } };
	fill_rects(frame, 4, rc);
	second_chip_icon(chip, x + 1, y + 1);
	if (mark == 1) corner(x + 13, y, rgba(231, 66, 57, 255));
	if (mark == 2) corner(x + 13, y, rgba(74, 231, 115, 255));
}

/* Chip entry `e` in the place of `p`'s cells at (x, y), its copies beside its code */
static void cell(const FolderPlaces *p, int x, int y, uint16_t e, int count, int how, int mark) {
	const SDL_Color gold = PET_GOLD, white = PET_WHITE;
	if (how & PUT) { e = S2.carried.chip; count = 1; }
	int chip = (int)chip_entry_id(e), code = (int)chip_entry_code(e), z = p->z;
	const SDL_Color *round = how & CURSOR ? &gold : how & HELD ? &white : NULL;
	x += (p->cw - 18 * z) / 2;
	gfx_magnify(z, x, y);
	if (how & (HELD | GONE)) fill_rect(x, y, 18, 18, PET_SLOT_EDGE);
	if (how & HELD) picture(x - 1, y - 2, chip, round, mark);
	else picture(x, y, how & GONE ? 0 : chip, round, mark);
	gfx_magnify(1, 0, 0);
	if (!chip || how & GONE) return;
	char s[8];
	if (count > 1) snprintf(s, sizeof s, "%c%d", code >= 26 ? '*' : 'A' + code, count);
	else snprintf(s, sizeof s, "%c", code >= 26 ? '*' : 'A' + code);
	text_draw(x + 9 * z, y + 17 * z + (z > 1), s, round ? *round : white, TEXT_CENTER);
}

/* how the chip in place `i` stands, of those the cursor, A's mark and a finger that carries one are on */
static int stands(int i, int cursor, int held, int from, int over) {
	if (!S2.carried.chip) return (i == cursor ? CURSOR : 0) | (i == held ? HELD : 0);
	return i == over ? CURSOR | (S2.carried.down ? PUT : 0) : i == from ? GONE : STANDS;
}

/* the folder's thirty chips in their rows */
static void folder_grid(const FolderPlaces *p) {
	for (int i = 0; i < BN6_FOLDER_ENTRIES; ++i) {
		int mark = i == S2.reg ? 1 : i == S2.tag[0] || i == S2.tag[1] ? 2 : 0;
		cell(p, p->folder.x + i % p->cols * p->cw, p->folder.y + i / p->cols * p->ch, S2.folder[i], 1,
			stands(i, S2.entry, S2.held, S2.carried.from, S2.carried.over), mark);
	}
}

/* its codes, the most held first: "A4 B4 *3", `code` lit */
static void codes_line(int x, int y, int right, int code) {
	int count[27] = { 0 };
	for (int i = 0; i < BN6_FOLDER_ENTRIES; ++i)
		if (chip_entry_id(S2.folder[i])) ++count[chip_entry_code(S2.folder[i]) < 27 ? chip_entry_code(S2.folder[i]) : 26];
	x = label(x, y, "Codes");
	for (int left = 1; left;) {
		int best = -1;
		for (int c = 0; c < 27; ++c)
			if (count[c] && (best < 0 || count[c] > count[best])) best = c;
		if (best < 0) break;
		char s[8];
		snprintf(s, sizeof s, "%c%d", best == 26 ? '*' : 'A' + best, count[best]);
		if (x + text_width(s) > right) break;
		text_draw(x, y, s, best == code ? PET_GOLD : PET_WHITE, TEXT_LEFT);
		x += text_width(s) + 7;
		count[best] = 0;
	}
}

/* its elements, each icon with its count */
static void elements_line(int x, int y, int right) {
	int count[11] = { 0 };
	for (int i = 0; i < BN6_FOLDER_ENTRIES; ++i) {
		int el = chip_entry_id(S2.folder[i]) ? second_chip_element((int)chip_entry_id(S2.folder[i])) : -1;
		if (el >= 0) ++count[el];
	}
	for (int el = 0; el < 11; ++el) {
		if (!count[el]) continue;
		char s[8];
		snprintf(s, sizeof s, "%d", count[el]);
		if (x + 18 + text_width(s) > right) break;
		second_element_icon(el, x, y - 2);
		text_draw(x + 18, y, s, PET_WHITE, TEXT_LEFT);
		x += 18 + text_width(s) + 8;
	}
}

/* its Megas and Gigas against the folder's limits */
static void ranks_line(int x, int y) {
	int mega = 0, giga = 0;
	for (int i = 0; i < BN6_FOLDER_ENTRIES; ++i) {
		int r = chip_entry_id(S2.folder[i]) ? second_chip_rank((int)chip_entry_id(S2.folder[i])) : -1;
		mega += r == RANK_MEGA;
		giga += r == RANK_GIGA;
	}
	char s[16];
	x = label(x, y, "Mega");
	snprintf(s, sizeof s, "%d/%d", mega, S2.mega_level);
	text_draw(x, y, s, PET_WHITE, TEXT_LEFT);
	x = label(x + text_width(s) + 14, y, "Giga");
	snprintf(s, sizeof s, "%d/%d", giga, S2.giga_level);
	text_draw(x, y, s, PET_WHITE, TEXT_LEFT);
}

/* page `page` of the pack, its left at x of the pack's part of the panel (gfx_draw_within's) */
static void pack_page(const FolderPlaces *p, int page, int x) {
	int first = page * second_folder_page(p);
	for (int i = 0; i < second_folder_page(p); ++i) {
		int k = first + i - S2.pack_first;
		if (k < 0 || k >= S2.npack) continue;
		cell(p, x + i % p->cols * p->cw, RAISED * p->z + i / p->cols * p->ch, S2.pack[k], S2.pack_count[k],
			stands(first + i, S2.pack_entry, S2.pack_held, S2.carried.pack_from, S2.carried.pack_over), 0);
	}
}

static void page_arrow(const FolderPlaces *p, int x, int y, bool next) {
	gfx_magnify(p->z, x, y);
	look_arrow(x, y, next);
	gfx_magnify(1, 0, 0);
}

/* the pack: its name, its page of so many with an arrow each way there is one, and that page, or the two a finger slides between */
static void pack(const FolderPlaces *p) {
	int pages = (S2.pack_lines + second_folder_page(p) - 1) / second_folder_page(p);
	text_draw(p->pack.x + 2, p->pack_name, S2.pack_lines ? "Pack" : "Pack: empty", S2.pack_side ? PET_GOLD : PET_CYAN_HI, TEXT_LEFT);
	if (pages > 1) {
		const int mid = p->next.x, y = p->pack_name + 6 - p->z * LOOK_ARROW_W / 2;
		char s[24];
		snprintf(s, sizeof s, "%d/%d", S2.pack_page + 1, pages);
		text_draw(mid, p->pack_name, s, PET_WHITE, TEXT_CENTER);
		if (S2.pack_page > 0) page_arrow(p, mid - ARROW_X - p->z * LOOK_ARROW_W, y, false);
		if (S2.pack_page < pages - 1) page_arrow(p, mid + ARROW_X, y, true);
	}
	/* (kept inside its part of the panel as it slides, and a raised chip's frame with it) */
	SDL_Rect in = { p->pack.x, p->pack.y - RAISED * p->z, p->pack.w, p->pack.h + RAISED * p->z };
	gfx_draw_within(&in);
	pack_page(p, S2.pack_page, S2.pack_shift);
	if (S2.pack_shift) pack_page(p, S2.pack_page + (S2.pack_shift < 0 ? 1 : -1), S2.pack_shift + (S2.pack_shift < 0 ? p->pack.w : -p->pack.w));
	gfx_draw_within(NULL);
}

/* the chip a finger carries, larger than where it lay: over the finger, which hides what is under it, so that the place
 * it would go to stands free; at the panel's top it stands beside that place */
static void carried(const FolderPlaces *p) {
	const SDL_Color gold = PET_GOLD;
	const SDL_Rect b = p->body;
	const int z = p->z + 1, half = 10 * z, beside = half + 10 * p->z + 2;
	if (!S2.carried.chip || S2.carried.down) return;
	int x = S2.carried.x, y = S2.carried.y - half - 6 * p->z, aside = SDL_clamp((b.y + half - y) * 2, 0, beside);
	x += x + aside + half > b.x + b.w ? -aside : aside;
	x = SDL_clamp(x, b.x + half, b.x + b.w - half) - 9 * z;
	y = SDL_max(y, b.y + half) - 9 * z;
	gfx_magnify(z, x, y);
	picture(x, y, (int)chip_entry_id(S2.carried.chip), &gold, 0);
	gfx_magnify(1, 0, 0);
}

int second_folder_makeup(int x, int y, int right, int code) {
	text_draw(x, y, "Folder", PET_CYAN_HI, TEXT_LEFT);
	codes_line(x, y + LINE_H, right, code);
	elements_line(x, y + 2 * LINE_H + 2, right);
	ranks_line(x, y + 3 * LINE_H + 4);
	return y + 4 * LINE_H + 4;
}

void second_folder_draw(const FolderPlaces *p) {
	const SDL_Rect b = p->body;
	int x = p->folder.x + 2, right = b.x + b.w - 4, y = p->makeup;
	fill_rect(b.x, b.y, b.w, b.h, PET_NAVY);
	/* (the side the editor is on: its name lit) */
	text_draw(x, p->name, "Folder", S2.pack_side ? PET_CYAN_HI : PET_GOLD, TEXT_LEFT);
	ranks_line(p->folder.x + p->folder.w / 2, p->name);
	folder_grid(p);
	if (p->lines) {
		fill_rect(b.x + 4, y, b.w - 8, 1, PET_SLOT_EDGE);
		codes_line(x, y + RULE_H, right, -1);
		if (p->lines > 1) elements_line(x, y + RULE_H + CODES_H + 2, right);
	}
	fill_rect(b.x + 4, p->pack_name - RULE_H, b.w - 8, 1, PET_SLOT_EDGE);
	pack(p);
	carried(p);
}
