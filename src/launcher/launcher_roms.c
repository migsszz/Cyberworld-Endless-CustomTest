/* launcher_roms.h. A file is told by its header's game code before it is
 * read whole (rom.c checks BN6's SHA-1, xrom_load an extra one's); a ROM
 * read once is never read again while the game holds pointers into it.
 * Cartridge 1 + i is extra ROM i (rom.h's XRomId), shown where it is
 * offered: one read for research alone is neither shown nor taken. */
#include "launcher_roms.h"

#include <dirent.h>
#include <stdlib.h>
#include <sys/stat.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <strings.h>

#include "bn5_gba.h"
#include "compat.h"
#include "crossmod.h"
#include "custom_cross.h"
#include "desktop.h"
#include "game.h"
#include "launcher_cross.h"
#include "launcher_text.h"
#include "options.h"
#include "platform.h"
#include "rom.h"
#include "bn5_ds.h"
#include "rom_file.h"
#include "rom_patch.h"
#include "startup.h"

#define HEAD 0xB0   /* a ROM's header as far as rom_code reads it */

_Static_assert(SLOTS == 1 + XROM_COUNT && SLOT_BN5 == 1 + XROM_BN5_DS_US && SLOT_BN4 == 1 + XROM_BN4_RED_SUN_US,
	"a cartridge an extra ROM, in XRomId's order");

bool roms_have(int slot) { return slot == SLOT_BN6 ? R.data != NULL : slot > 0 && xrom_loaded(slot - 1); }

static const char *base_name(const char *path) {
	const char *a = strrchr(path, '/'), *b = strrchr(path, '\\');
	if (b && (!a || b > a)) a = b;
	return a ? a + 1 : path;
}

size_t roms_file_size(int slot) { return slot == SLOT_BN5 ? BN5_DS_SIZE : GBA_ROM_SIZE; }

#if defined(CW_DESKTOP) || CW_SHARE
/* Write the bytes we checked, even if a removable drive has gone away.
 * Two players' dumps are often both called game.gba. Never replace a
 * file (even a bad copy), or reuse a name without checking what is in it.
 * It takes its name once it is whole, so a look at the folder meanwhile
 * finds no half of one. */
static bool write_copy(const char *name, const char *dir, const uint8_t *data, size_t size) {
	char to[1200], part[1210];
	struct stat st;
	int i = 0;
	for (; i < 100; ++i) {
		if (i) snprintf(to, sizeof to, "%s/%d-%s", dir, i, name);
		else snprintf(to, sizeof to, "%s/%s", dir, name);
		if (stat(to, &st)) break;
	}
	if (i == 100) return false;
	snprintf(part, sizeof part, "%s.part", to);
	FILE *out = fopen(part, "wb");
	if (!out) return false;
	bool ok = fwrite(data, 1, size, out) == size && cw_fsync_file(out);
	ok = fclose(out) == 0 && ok;
	ok = ok && cw_rename(part, to);
	if (!ok) remove(part);
	return ok;
}
#endif

/* A second valid edition fills the same slot. Compare with the identity
 * on disk, never with a buffer laid out anew (rebased). */
static bool verified(const uint8_t *data, size_t size, int slot) {
	const char *code = rom_code(data), *sha1 = NULL;
	const RomHack *hack = slot == SLOT_BN6 ? rom_hack_of(code, (long)size, size > ROM_HACK_MARK ? data[ROM_HACK_MARK] : -1) : NULL;
	if (hack) sha1 = hack->sha1;
	else if (slot != SLOT_BN6) sha1 = xrom_of_code(code) == slot - 1 ? xrom_edition(code)->sha1 : NULL;
	else if (rom_edition(code)) sha1 = rom_edition(code)->sha1;
	char hex[41];
	if (!sha1) return false;
	sha1_hex(data, size, hex);
	return !strcmp(hex, sha1);
}

#if defined(CW_DESKTOP) || CW_SHARE
/* `file`, a verified cartridge's */
static bool write_edition(int slot, const char *dir, const uint8_t *file) {
	const char *name = slot == SLOT_BN6 ? "bn6g.gba" : xrom_edition(rom_code(file))->file;
	return write_copy(name, dir, file, roms_file_size(slot));
}
#endif

#ifdef CW_DESKTOP
/* ... a hack's, larger and under its own name */
static bool write_hack(const RomHack *hack, const char *dir, const uint8_t *file) {
	char name[48];
	snprintf(name, sizeof name, "bn6-%s.gba", hack->folder);
	return write_copy(name, dir, file, hack->size);
}
#endif

#if CW_SHARE
ShareKept roms_keep_sent(int slot, const uint8_t *data, size_t n, const char *dir) {
	if (n != roms_file_size(slot) || !verified(data, n, slot)) return SHARE_WRONG;
	cw_mkdir(dir);
	return write_edition(slot, dir, data) ? SHARE_KEPT : SHARE_UNWRITTEN;
}
#else
ShareKept roms_keep_sent(int slot, const uint8_t *data, size_t n, const char *dir) {
	(void)slot;
	(void)data;
	(void)n;
	(void)dir;
	return SHARE_UNWRITTEN;
}
#endif

#ifdef CW_DESKTOP
/* Its buffer no longer holds the file's own bytes: the DS cartridge's, Blue
 * Moon's and a Japanese one's are laid out for the readers (docs/rom/). */
static bool rebased(int slot) {
	if (slot == SLOT_BN6) return R.layout->jp != NULL;
	return slot == SLOT_BN5 || XR[slot - 1].layout->jp || xrom_blue_moon();
}

static bool keep_patch(const RomHack *hack, const char *path, const char *dir);

static bool keep_copy(int slot, const char *dir) {
	const RomHack *hack = slot == SLOT_BN6 ? R.layout->hack : NULL;
	if (hack && rom_patch_name(R.path)) return keep_patch(hack, R.path, dir);
	if (!hack && !rebased(slot)) return write_edition(slot, dir, slot == SLOT_BN6 ? R.data : XR[slot - 1].data);
	/* (a hack's from its file too: parts of it may be put back in the buffer, rom_hack_parts.h) */
	size_t size = hack ? hack->size : roms_file_size(slot);
	uint8_t *raw = malloc(size);
	bool ok = raw && rom_file_read(slot == SLOT_BN6 ? R.path : XR[slot - 1].path, raw, size) &&
		verified(raw, size, slot) && (hack ? write_hack(hack, dir, raw) : write_edition(slot, dir, raw));
	free(raw);
	return ok;
}
#endif

static bool same_rom(const char *path, int slot, size_t size) {
	uint8_t *data = malloc(size);
	bool same = data && rom_file_read(path, data, size) && verified(data, size, slot);
	free(data);
	return same;
}

/* ---- BN6's cartridge and a hack of it (rom_hack.h) ---- */

bool roms_hacks(void) { return rom_hack_at(0) != NULL; }

/* The bytes of a BN6 file: a hack's its own, else a cartridge's */
static size_t bn6_size(const RomHack *hack) { return hack ? hack->size : GBA_ROM_SIZE; }

static bool is_hack(const char *path, void *hack) { return rom_patch_of(path) == hack && same_rom(path, SLOT_BN6, bn6_size(hack)); }

/* Whether `dir` holds `hack` whole (NULL: a cartridge) */
static bool bn6_in(const char *dir, const RomHack *hack) {
	DIR *d = opendir(dir);
	if (!d) return false;
	struct dirent *e;
	bool found = false;
	while (!found && (e = readdir(d))) {
		char path[1024];
		uint8_t head[HEAD];
		if (e->d_name[0] == '.' || !rom_file_ours(e->d_name)) continue;
		if (snprintf(path, sizeof path, "%s/%s", dir, e->d_name) >= (int)sizeof path) continue;
		long size = rom_file_head(path, head, sizeof head);
		found = size == (long)bn6_size(hack) && rom_edition(rom_code(head)) && rom_patch_hack(path, head, size) == hack && same_rom(path, SLOT_BN6, (size_t)size);
	}
	closedir(d);
	return found || (hack && rom_patch_each(dir, is_hack, (void *)(uintptr_t)hack));
}

bool roms_turn(const char *rom_dir, char *out, size_t n) {
	if (!roms_hacks() || !roms_have(SLOT_BN6)) return false;
	const RomHack *in = R.layout->hack, *next;
	/* (the cartridge, then the hacks in their order, and round: at -1 the cartridge) */
	int all = 0, at = -1;
	while (rom_hack_at(all)) ++all;
	for (int i = 0; i < all; ++i)
		if (rom_preferred(rom_hack_at(i))) at = i;
	for (int i = 0; i < all; ++i) {
		at = at + 1 < all ? at + 1 : -1;
		next = at < 0 ? NULL : rom_hack_at(at);
		/* (back to the one that is in, no restart needed) */
		if (next != in && !bn6_in(rom_dir, next)) continue;
		if (!rom_choice_write(next, false)) return false;
		note_turned(next, next != in, out, n);
		return true;
	}
	return false;
}

#ifdef CW_DESKTOP
/* A hack picked as its patch: the patch kept beside the cartridge it changes, which is in */
static bool keep_patch(const RomHack *hack, const char *path, const char *dir) {
	char name[48];
	uint8_t *raw = malloc(GBA_ROM_SIZE);   /* (longer than a patch) */
	if (!raw || (!bn6_in(dir, NULL) && !(rom_patch_cartridge(path, hack, raw) && write_edition(SLOT_BN6, dir, raw)))) { free(raw); return false; }
	FILE *f = hack->patch_size <= GBA_ROM_SIZE ? fopen(path, "rb") : NULL;
	snprintf(name, sizeof name, "bn6-%s.ips", hack->folder);
	bool ok = f && fread(raw, 1, hack->patch_size, f) == hack->patch_size && write_copy(name, dir, raw, hack->patch_size);
	if (f) fclose(f);
	free(raw);
	return ok;
}

/* The other BN6's copy in the ROM folder, its patch's where that is what was picked and its cartridge is in */
static bool keep_second(const char *path, const RomHack *hack, const char *dir, size_t size) {
	uint8_t *raw = malloc(size);
	bool ok = raw && rom_file_read(path, raw, size) && verified(raw, size, SLOT_BN6);
	if (ok && rom_patch_name(path) && !R.layout->jp) ok = keep_patch(hack, path, dir);
	else if (ok) ok = hack ? write_hack(hack, dir, raw) : write_edition(SLOT_BN6, dir, raw);
	free(raw);
	return ok;
}
#endif

/* Another BN6 picked, `hack` (NULL the cartridge): a copy beside the one that is in */
static bool kept_beside(const char *path, const RomHack *hack, const char *rom_dir) {
	if (bn6_in(rom_dir, hack)) return true;
#ifdef CW_DESKTOP
	return keep_second(path, hack, rom_dir, bn6_size(hack));
#else
	(void)path;
	return false;
#endif
}

/* All those of one go kept, and the last the choice: the game holds
 * pointers into the one that is in, so the next start reads the new one */
static bool swapped(RomScan *scan, const char *rom_dir) {
	/* (and the one that is in, where it came from another folder: the Add-ons page offers what stands together) */
	if (R.path[0]) kept_beside(R.path, R.layout->hack, rom_dir);
	return kept_beside(scan->swap, scan->swap_to, rom_dir) && rom_choice_write(scan->swap_to, false);
}

/* Explicit picks get an answer even for an unrelated file. In a library
 * only report a close match for a slot that is still empty. */
static void refused(RomScan *scan, int slot, const char *file, const char *why, bool picked) {
	if (picked) {
		if (!scan->rejected++) note_refused(file, why, scan->problem, sizeof scan->problem);
	} else if (slot >= 0 && !scan->near_miss[slot][0]) note_refused(file, why, scan->near_miss[slot], sizeof scan->near_miss[slot]);
}

/* A file whose header no slot takes */
static int no_slot(const char *path, const uint8_t *head, long size, RomScan *scan, bool picked) {
	const char *code = rom_code(head), *file = base_name(path);
	/* (taken or refused once the whole drop is in: gba_in) */
	if (picked && rom_bn5_gba(head, size)) { snprintf(scan->gba, sizeof scan->gba, "%s", path); return -1; }
	int other = refuse_slot(code);
	if (picked || other >= 0) refused(scan, other == SLOT_BN5 ? NEAR_GBA : other, file, refuse_why(code, -1), picked);
	return -1;
}

/* The file at `path` read into its slot, or, that one filled, compared with the edition in it */
static bool slot_takes(const char *path, int slot, size_t size, const RomHack *hack) {
	char msg[512];
	if (size != (hack ? hack->size : roms_file_size(slot))) return false;
	if (roms_have(slot)) return same_rom(path, slot, size);
	return slot == SLOT_BN6 ? rom_load_file(path, msg, sizeof msg) : xrom_load(path);
}

/* One more BN6 to keep beside the choice */
static void also(RomScan *scan, const char *path, const RomHack *hack) {
	for (int i = 0; i < 3; ++i) {
		if (scan->also[i][0] && scan->also_to[i] != hack) continue;
		snprintf(scan->also[i], sizeof scan->also[i], "%s", path);
		scan->also_to[i] = hack;
		return;
	}
}

/* A picked BN6 becomes the one chosen; true where the other is in, and it waits for the next start */
static bool picked_bn6(const char *path, const RomHack *hack, bool have, RomScan *scan) {
	if (have && hack != R.layout->hack) {
		if (scan->swap[0] && scan->swap_to != hack) also(scan, scan->swap, scan->swap_to);
		snprintf(scan->swap, sizeof scan->swap, "%s", path);
		scan->swap_to = hack;
		return true;
	}
	if (!rom_preferred(hack)) rom_choice_write(hack, false);
	return false;
}

/* A file with no ROM to read in it */
static int no_rom(const char *path, long size, bool packed, RomScan *scan, bool picked) {
	const char *file = base_name(path);
	if (size == ROM_FILE_NONE && picked && custom_cross_here() && (crossmod_there(path) || crossmod_foe_there(path))) {
		snprintf(scan->cross, sizeof scan->cross, "%s", path);
		return -1;
	}
	if (size == ROM_FILE_NO_BASE && picked && !scan->patch_last) {
		char *to = scan->patch[scan->patch[0][0] != 0];
		snprintf(to, sizeof scan->patch[0], "%s", path);
		return -1;
	}
	LauncherWord why = packed ? W_UNPACK : size == ROM_FILE_NONE ? W_NO_MEMBER : size == ROM_FILE_NO_BASE ? W_NO_BASE : size == ROM_FILE_UNKNOWN ? W_NO_PATCH :
		rom_file_zipped(file) ? W_BAD_ZIP : size == ROM_FILE_BAD ? W_UNREADABLE : W_NOT_ROM;
	refused(scan, -1, file, launcher_word(why), picked);
	return -1;
}

static int read_one(const char *path, RomScan *scan, bool picked) {
	const char *file = base_name(path);
	uint8_t head[HEAD];
	size_t n = strlen(file);
	bool packed = (n > 3 && !strcasecmp(file + n - 3, ".7z")) || (n > 4 && !strcasecmp(file + n - 4, ".rar"));
	long size = packed ? 0 : rom_file_head(path, head, sizeof head);
	if (size < HEAD) return no_rom(path, size, packed, scan, picked);
	const char *code = rom_code(head);
	int x = xrom_of_code(code);
	int slot = rom_edition(code) ? SLOT_BN6 : x >= 0 ? 1 + x : -1;
	if (slot < 0) return no_slot(path, head, size, scan, picked);
	bool have = roms_have(slot);
	if (have && !picked) return slot;
	const RomHack *hack = slot == SLOT_BN6 ? rom_patch_hack(path, head, size) : NULL;
	if (slot == SLOT_BN6 && !picked && !rom_preferred(hack)) {
		snprintf(scan->second, sizeof scan->second, "%s", path);
		return -1;
	}
	if (!slot_takes(path, slot, (size_t)size, hack)) {
		refused(scan, slot, file, refuse_why(code, slot), picked);
		return -1;
	}
	if (slot == SLOT_BN6 && picked && picked_bn6(path, hack, have, scan)) return slot;
	if (have) scan->already |= 1u << slot;
	return slot;
}

/* A patch in a folder of the ROM folder, as if it were beside the ROMs */
static bool patch_there(const char *path, void *scan) {
	read_one(path, scan, false);
	return roms_have(SLOT_BN6);
}

static bool patch_also(const char *path, void *scan) {
	also(scan, path, rom_patch_of(path));
	return false;
}

/* The known patches of a folder picked, kept without being chosen: the Add-ons page offers them */
static void folder_patches(const char *dir, RomScan *scan) {
	DIR *d = rom_hack_at(0) ? opendir(dir) : NULL;
	struct dirent *e;
	char path[1024];
	while (d && (e = readdir(d)))
		if (rom_patch_name(e->d_name) && snprintf(path, sizeof path, "%s/%s", dir, e->d_name) < (int)sizeof path && rom_patch_of(path))
			patch_also(path, scan);
	if (d) closedir(d);
	rom_patch_each(dir, patch_also, scan);
}

/* A folder deliberately picked or dropped includes its immediate children.
 * Never follow a tree on a background search or on a single file pick. */
static bool scan_folder(const char *dir, RomScan *scan, bool children) {
	DIR *d = opendir(dir);
	if (!d) return false;
	struct dirent *e;
	while (roms_missing() && (e = readdir(d))) {
		if (e->d_name[0] == '.') continue;
		bool candidate = rom_file_ours(e->d_name);
		if (!candidate && !children) continue;
		char path[1024];
		if (snprintf(path, sizeof path, "%s/%s", dir, e->d_name) >= (int)sizeof path) continue;
		struct stat st;
		if (stat(path, &st)) continue;
		if (candidate && S_ISREG(st.st_mode)) read_one(path, scan, false);
		else if (children && S_ISDIR(st.st_mode)) scan_folder(path, scan, false);
	}
	closedir(d);
	if (!children && !roms_have(SLOT_BN6)) rom_patch_each(dir, patch_there, scan);
	return true;
}

/* The BN6 passed over, where the one chosen was in none of the folders */
static void second_in(RomScan *scan) {
	char msg[512];
	if (scan->second[0] && !roms_have(SLOT_BN6) && !rom_load_file(scan->second, msg, sizeof msg))
		refused(scan, SLOT_BN6, base_name(scan->second), launcher_word(W_REPLACE), false);
}

void roms_take(const char *path, RomScan *scan) {
	struct stat st;
	if (!stat(path, &st) && S_ISDIR(st.st_mode)) {
		if (!scan_folder(path, scan, true)) refused(scan, -1, base_name(path), launcher_word(W_UNREADABLE), true);
		second_in(scan);
		folder_patches(path, scan);
		return;
	}
	int slot = read_one(path, scan, true);
	if (slot < 0 || !roms_missing()) return;
	/* rom_load_file has already looked beside a newly loaded Gregar. */
	if (slot == SLOT_BN6 && !(scan->before & (1u << SLOT_BN6))) return;
	char dir[1024];
	size_t len = (size_t)(base_name(path) - path);
	if (len > 1 && path[len - 2] != ':') --len;
	snprintf(dir, sizeof dir, "%.*s", (int)len, path);
	if (!len) snprintf(dir, sizeof dir, ".");
	if (!strcmp(dir, scan->beside)) return;
	snprintf(scan->beside, sizeof scan->beside, "%s", dir);
	scan_folder(dir, scan, false);
}

#ifdef CW_DESKTOP
static bool visit(const char *dir, void *ctx) {
	scan_folder(dir, ctx, false);
	return !roms_missing();
}
#endif

static void look(const char *rom_dir, bool defaults, RomScan *scan) {
	if (rom_dir) scan_folder(rom_dir, scan, false);
	scan->local = roms_loaded();
#ifdef CW_DESKTOP
	if (!defaults || !roms_missing()) return;
	char dirs[4][600];
	int n = desktop_rom_dirs(dirs);
	for (int i = 1; i < n; ++i)
		if (visit(dirs[i], scan)) return;
	desktop_rom_folders(visit, scan);
#else
	(void)defaults;
#ifdef CW_IOS
	scan_folder(data_home(), scan, false);
#endif
#endif
}

void roms_reload(const char *rom_dir, bool defaults, RomScan *scan) {
	look(rom_dir, defaults, scan);
	second_in(scan);
}

/* ---- BN5's GBA version, for its music alone (bn5_gba.h) ---- */

/* its copy, as Android's and iOS's looks and the browser's page name it too */
#define GBA_COPY "bn5c.gba"

bool roms_picked_gba(RomScan *scan) {
	if (bn5_gba_there()) return false;
	bn5_gba_look();
	if (!bn5_gba_there()) return false;
	scan->music = options_bn5_keep(true);
	if (!scan->music) refused(scan, SLOT_BN5, GBA_COPY, launcher_word(W_GBA_SILENT), true);
	return true;
}

#ifdef CW_DESKTOP
static bool keep_gba(const char *path, const char *dir) {
	if (bn5_gba_in(dir)) return true;
	uint8_t *raw = malloc(GBA_ROM_SIZE);
	bool ok = raw && rom_file_read(path, raw, GBA_ROM_SIZE) && write_copy(GBA_COPY, dir, raw, GBA_ROM_SIZE);
	free(raw);
	return ok;
}
#endif

/* The one handed over: BN5's songs play from it, and a copy is kept beside
 * the others'. Without the DS ROM it is told as it always was, a game that
 * fills no slot */
static void gba_in(RomScan *scan, const char *rom_dir) {
	uint8_t head[HEAD];
	const char *file = base_name(scan->gba);
	if (!scan->gba[0]) return;
	if (!roms_have(SLOT_BN5)) {
		if (rom_file_head(scan->gba, head, sizeof head) >= HEAD) refused(scan, SLOT_BN5, file, refuse_why(rom_code(head), -1), true);
	} else if (!bn5_gba_take(scan->gba)) refused(scan, SLOT_BN5, file, launcher_word(W_GBA_SILENT), true);
	else scan->music = options_bn5_keep(true);
#ifdef CW_DESKTOP
	if (scan->music && !keep_gba(scan->gba, rom_dir) && !scan->problem[0])
		snprintf(scan->problem, sizeof scan->problem, "%s", launcher_word(W_GBA_LOST));
#else
	(void)rom_dir;
#endif
}

/* Why the scan left something out: a refusal of a pick, else a near miss of an empty slot */
static const char *left_out(const RomScan *scan, unsigned added) {
	const char *why = scan->problem;
	for (int s = 0; !*why && s < SLOTS; ++s)
		if (!roms_have(s) && scan->near_miss[s][0]) why = scan->near_miss[s];
	/* (BN5's GBA version beside a ROM that came in is no fault of that one's) */
	if (!*why && !added && !scan->already && !roms_have(SLOT_BN5)) why = scan->near_miss[NEAR_GBA];
	return why;
}

static bool also_kept(const RomScan *scan, const char *rom_dir) {
	bool ok = true;
	for (int i = 0; i < 3 && scan->also[i][0]; ++i)
		if (roms_have(SLOT_BN6) && !kept_beside(scan->also[i], scan->also_to[i], rom_dir)) ok = false;
	return ok;
}

bool roms_patches(const char *dir, const char *rom_dir) {
	RomScan scan = { 0 };
	folder_patches(dir, &scan);
	return also_kept(&scan, rom_dir) && (!scan.also[0][0] || kept_beside(R.path, R.layout->hack, rom_dir));
}

/* The set changed only after every file in the drop has had its turn.
 * One bad pick cannot hide the good ones, or vice versa. */
/* What goes beside the ROMs kept: the patches, the other one turned to, a custom Cross's file; false where one of them could not be */
static bool beside_in(RomScan *scan, const char *rom_dir, bool *turned, bool *cross) {
	char kept_as[256];
	bool kept = also_kept(scan, rom_dir);
	*turned = scan->swap[0] && swapped(scan, rom_dir);
	*cross = scan->cross[0] && cross_file_keep(scan->cross, rom_dir, kept_as, sizeof kept_as);
	return kept && *turned == (scan->swap[0] != 0) && *cross == (scan->cross[0] != 0);
}

int roms_result(RomScan *scan, const char *rom_dir, char *out, size_t n) {
	/* (a patch dropped before the cartridge it changes) */
	scan->patch_last = true;
	for (int i = 0; i < 2; ++i)
		if (scan->patch[i][0]) read_one(scan->patch[i], scan, true);
	unsigned in = roms_loaded(), added = in & ~scan->before, lost = 0;
#ifdef CW_DESKTOP
	for (int i = 0; i < SLOTS; ++i)
		if ((added & ~scan->local) & (1u << i))
			if (!keep_copy(i, rom_dir)) lost |= 1u << i;
#endif
	gba_in(scan, rom_dir);
	bool turned = false, cross = false;
	if (!beside_in(scan, rom_dir, &turned, &cross) && !scan->problem[0]) snprintf(scan->problem, sizeof scan->problem, "%s", launcher_word(W_GBA_LOST));
	const char *why = left_out(scan, added);
	scan->copy_failed = lost != 0;
	char games[600] = "";
	if (cross) snprintf(games, sizeof games, "%s", launcher_word(W_CROSS_IN));
	if (lost) note_not_kept(lost, games, sizeof games);
	else if (*why) note_problem(why, scan->rejected, added, games, sizeof games);
	else if (turned) note_turned(scan->swap_to, true, games, sizeof games);
	else if (added || scan->already) note_added(added, scan->already, in, games, sizeof games);
	if (scan->music && games[0]) snprintf(out, n, "%s %s", launcher_word(W_GBA_TOO), games);
	else snprintf(out, n, "%s", scan->music ? launcher_word(W_GBA_ON) : games);
	return lost || *why ? NOTE_BAD : added || scan->music || turned || cross ? NOTE_GOOD : NOTE_INFO;
}

/* ---- first visit ---- */

static void record_path(char *out, size_t n) { snprintf(out, n, "%s/launcher.ini", data_home()); }

bool roms_visited(void) {
	char path[600];
	record_path(path, sizeof path);
	struct stat st;
	return stat(path, &st) == 0;
}

void roms_record_write(void) {
	if (roms_visited()) return;
	char path[600];
	record_path(path, sizeof path);
	FILE *f = fopen(path, "w");
	if (!f) return;
	fputs("# Delete this file to see the ROMs screen at the next start.\n", f);
	fclose(f);
	platform_persist();
}
