/* second_read.h: the folder and the pack, as the save has them and, while
 * BN6's folder editor is open, as its own lists do (folder_editor.h). */
#include "second_read.h"

#include "director.h"
#include "emu.h"
#include "folder_editor.h"
#include "second_state.h"

/* (outside the folder editor BN6's counts hold the folder's copies too,
 * which the editor takes out while it is open: watched, the folder's four
 * Cannons read 2 and 2 on the map, 0 and 0 in the editor) */
int second_pack_now(uint16_t *entry, uint8_t *count, int most, bool apart) {
	static uint16_t all[400];
	static uint8_t copies[400];
	uint16_t folder[BN6_FOLDER_ENTRIES];
	int n = director_pack_now(all, copies, 400), k = 0;
	if (!apart) director_folder_now(folder);
	for (int i = 0; i < n && k < most; ++i) {
		int c = copies[i];
		for (int f = 0; !apart && f < BN6_FOLDER_ENTRIES; ++f) c -= folder[f] == all[i];
		if (c <= 0) continue;
		entry[k] = all[i];
		count[k++] = (uint8_t)c;
	}
	return k;
}

/* an entry of the folder's (0xFF none) as an index, -1 for none */
static int entry_of(int v) { return v < BN6_FOLDER_ENTRIES ? v : -1; }

/* The Megas and Gigas the folder may hold; and with them the folder */
static void read_limits(void) {
	S2.mega_level = emu_read8(BN6_NAVI_MEGA_LEVEL);
	S2.giga_level = emu_read8(BN6_NAVI_GIGA_LEVEL);
}

void second_read_makeup(void) {
	director_folder_now(S2.folder);
	read_limits();
}

/* The editor's own lists: the folder and the pack are made of them only as it is left (folder_editor.h) */
static void read_editor(const FolderEditor *e) {
	bool pack = e->side == EDIT_PACK;
	for (int i = 0; i < BN6_FOLDER_ENTRIES; ++i) S2.folder[i] = folder_editor_line(EDIT_FOLDER, i, NULL);
	S2.reg = e->regular;
	S2.tag[0] = e->tag[0];
	S2.tag[1] = e->tag[1];
	S2.pack_lines = e->count[EDIT_PACK];
	S2.pack_side = pack;
	S2.entry = pack ? -1 : e->at[EDIT_FOLDER];
	S2.pack_entry = pack ? e->at[EDIT_PACK] : -1;
	S2.held = e->held_side == EDIT_FOLDER ? e->held : -1;
	S2.pack_held = e->held_side == EDIT_PACK ? e->held : -1;
}

/* the pack by chip, as the folders' list has it: read every quarter second, 314 chips' counts */
static struct { uint16_t chip[400]; uint8_t copies[400]; int n; } packed;

/* whether the editor is at its fade in or out, its lists not there: the panel stands as it was */
static bool editor_between(const FolderEditor *open) { return !open && S2.context == SECOND_EDIT && S2.since; }

/* The folder, its limits and its marks, the pack's lines; in the editor
 * its cursor and the line A marked */
void second_read_folder(void) {
	FolderEditor now;
	const FolderEditor *e = folder_editor_now(&now) ? &now : NULL;
	read_limits();
	if (e) read_editor(e);
	if (e || editor_between(e)) return;
	director_folder_now(S2.folder);
	S2.reg = entry_of(emu_read8(BN6_NAVI_FOLDER1_REG));
	S2.tag[0] = entry_of(emu_read8(BN6_NAVI_FOLDER1_TAG));
	S2.tag[1] = entry_of(emu_read8(BN6_NAVI_FOLDER1_TAG2));
	S2.pack_side = false;
	S2.entry = S2.pack_entry = S2.held = S2.pack_held = -1;
	if (S2.since % 15 == 0) packed.n = second_pack_now(packed.chip, packed.copies, (int)(sizeof packed.chip / sizeof *packed.chip), false);
	S2.pack_lines = packed.n;
}

void second_read_pack(int first, int n) {
	FolderEditor now;
	const FolderEditor *e = folder_editor_now(&now) ? &now : NULL;
	if (editor_between(e)) return;
	S2.pack_first = first;
	S2.npack = 0;
	for (int i = first; i < S2.pack_lines && S2.npack < n && S2.npack < SECOND_PACK_READ; ++i, ++S2.npack) {
		int copies = e ? 0 : packed.copies[i];
		S2.pack[S2.npack] = e ? folder_editor_line(EDIT_PACK, i, &copies) : packed.chip[i];
		S2.pack_count[S2.npack] = (uint8_t)(copies < 100 ? copies : 99);   /* (99, BN6's most) */
	}
}
