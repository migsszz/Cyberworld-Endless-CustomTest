/* folder_editor.h */
#include "folder_editor.h"

#include "bn6_pet.h"
#include "bn6.h"
#include "chip_entry.h"
#include "emu.h"

#define ITEM_CODE_BITS (16 - CHIP_ID_BITS)   /* a line's item: id << ITEM_CODE_BITS | code (xchips_wide.h) */
#define DESCRIBED 40                         /* the pack's lines a state names */

static uint32_t state(void) { return emu_read32(BN6_TOOLKIT + BN6_TOOLKIT_SUBMENU); }

/* a line's number, BN6's 0xFFFF for none as -1 */
static int line_or_none(uint32_t v) { return v < BN6_FOLDER_ENTRIES ? (int)v : -1; }

/* (its folder's lines and its pack's: the same fields BN6_EDIT_PACK_ROW - BN6_EDIT_ROW apart) */
static void read_list(FolderEditor *e, EditSide side, uint32_t at) {
	e->count[side] = emu_read16(at + BN6_EDIT_COUNT);
	e->scroll[side] = emu_read16(at + BN6_EDIT_SCROLL);
	e->at[side] = e->scroll[side] + emu_read16(at + BN6_EDIT_ROW);
}

/* what it does at `step`, `side` beside it */
static EditorDoes does_at(uint32_t at, int step, int side) {
	if (step == BN6_EDIT_LISTS) return side == BN6_EDIT_SORT ? EDITOR_MENU : side == BN6_EDIT_SLIDE ? EDITOR_BUSY : EDITOR_TAKES;
	if (step == BN6_EDIT_MESSAGE) return EDITOR_MESSAGE;
	if (step != BN6_EDIT_MENU) return EDITOR_BUSY;
	if (side != BN6_EDIT_ASKS_REGULAR && side != BN6_EDIT_ASKS_TAG) return EDITOR_MENU;
	bool says = emu_read32(BN6_CHATBOX_FLAGS) & BN6_CHAT_ACTIVE;
	if (emu_read32(at + BN6_EDIT_ASKS) == (side == BN6_EDIT_ASKS_TAG ? BN6_EDIT_ASKS_KEYS : 0)) return says ? EDITOR_PROMPT : EDITOR_ASKS;
	return says ? EDITOR_MESSAGE : EDITOR_BUSY;
}

bool folder_editor_now(FolderEditor *e) {
	if (emu_read8(emu_read32(BN6_TOOLKIT)) != BN6_MODE_SUBMENU) return false;
	uint32_t at = state();
	if (emu_read8(at) != BN6_SUBMENU_EDIT || emu_read8(at + BN6_SUBMENU_STATE) != BN6_EDIT_OPEN) return false;
	int step = emu_read8(at + BN6_SUBMENU_STEP), side = emu_read8(at + BN6_EDIT_SIDE), slid = emu_read8(at + BN6_EDIT_FROM);
	bool slides = step == BN6_EDIT_LISTS && side == BN6_EDIT_SLIDE;
	e->does = does_at(at, step, side);
	/* (a slide goes from the side it left; a message and a menu go back to the one they came over) */
	e->side = slides ? (slid == BN6_EDIT_PACK ? EDIT_FOLDER : EDIT_PACK) : (e->does == EDITOR_TAKES ? side : slid) == BN6_EDIT_PACK ? EDIT_PACK : EDIT_FOLDER;
	read_list(e, EDIT_FOLDER, at);
	read_list(e, EDIT_PACK, at + BN6_EDIT_PACK_ROW - BN6_EDIT_ROW);
	int held = emu_read8(at + BN6_EDIT_HELD);
	e->held_side = held == EDIT_PACK + 1 ? EDIT_PACK : EDIT_FOLDER;
	e->held = held ? emu_read16(at + BN6_EDIT_HELD_LINE) : -1;
	e->regular = line_or_none(emu_read16(at + BN6_EDIT_REGULAR));
	for (int i = 0; i < 2; ++i) e->tag[i] = line_or_none(emu_read32(at + BN6_EDIT_TAGS + 4u * (uint32_t)i));
	return true;
}

uint16_t folder_editor_line(EditSide side, int i, int *copies) {
	uint32_t at = (side == EDIT_PACK ? BN6_EDIT_PACK_LIST : BN6_EDIT_FOLDER) + (uint32_t)i * BN6_EDIT_LINE;
	int most = emu_read16(state() + (side == EDIT_PACK ? BN6_EDIT_PACK_COUNT : BN6_EDIT_COUNT));
	unsigned item = i >= 0 && i < most ? emu_read16(at + BN6_EDIT_LINE_ITEM) : 0;
	if (copies) *copies = !item ? 0 : side == EDIT_PACK ? emu_read16(at + BN6_EDIT_LINE_COPIES) : 1;
	return item ? chip_entry(item >> ITEM_CODE_BITS, item & ((1u << ITEM_CODE_BITS) - 1)) : 0;
}

/* a chip as a state writes it, "1A": its id and its code's letter; "-" an empty slot */
static void describe_chip(FILE *f, uint16_t chip) {
	unsigned code = chip_entry_code(chip);
	if (!chip) fputs(" -", f);
	else fprintf(f, " %u%c", chip_entry_id(chip), code < 26 ? (int)('A' + code) : '*');
}

void folder_editor_describe(FILE *f) {
	static const char *const side[EDIT_SIDES] = { "folder", "pack" }, *const does[] = { "takes", "busy", "message", "menu", "prompt", "asks" };
	FolderEditor e;
	if (!folder_editor_now(&e)) return;
	fprintf(f, "editor %s\neditside %s\neditfolder %d\neditpack %d\n", does[e.does], side[e.side], e.at[EDIT_FOLDER], e.at[EDIT_PACK]);
	fprintf(f, "editregular %d\nedittags %d %d\n", e.regular, e.tag[0], e.tag[1]);
	if (e.held < 0) fputs("editheld none\n", f);
	else fprintf(f, "editheld %s %d\n", side[e.held_side], e.held);
	fputs("editchips", f);
	for (int i = 0; i < e.count[EDIT_FOLDER]; ++i) describe_chip(f, folder_editor_line(EDIT_FOLDER, i, NULL));
	fprintf(f, "\neditpacked %d:", e.count[EDIT_PACK]);
	for (int i = 0, n; i < e.count[EDIT_PACK] && i < DESCRIBED; ++i) {
		describe_chip(f, folder_editor_line(EDIT_PACK, i, &n));
		fprintf(f, "x%d", n);
	}
	fputc('\n', f);
}
