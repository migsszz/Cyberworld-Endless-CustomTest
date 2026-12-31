/* rom_patch.h. An IPS file is "PATCH", then records in the order of their
 * places: three bytes of offset, two of length and that many bytes, or a
 * length of 0, two bytes of count and the one byte repeated; "EOF" ends it. */
#include "rom_patch.h"

#include <dirent.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>

#include "rom.h"
#include "rom_file.h"

#define HEAD 0xB0   /* a header as far as its game code */

static const uint8_t *base_in;

void rom_patch_base(const uint8_t *data) { base_in = data; }

bool rom_patch_name(const char *name) {
	size_t n = name ? strlen(name) : 0;
	return rom_hack_at(0) && n > 4 && !strcasecmp(name + n - 4, ".ips");
}

const RomHack *rom_patch_of(const char *path) {
	char magic[5];
	FILE *f = rom_patch_name(path) ? fopen(path, "rb") : NULL;
	if (!f) return NULL;
	bool ips = fread(magic, 1, sizeof magic, f) == sizeof magic && !memcmp(magic, "PATCH", sizeof magic);
	long size = ips && !fseek(f, 0, SEEK_END) ? ftell(f) : -1;
	fclose(f);
	for (int i = 0; size > 0 && rom_hack_at(i); ++i)
		if ((size_t)size == rom_hack_at(i)->patch_size) return rom_hack_at(i);
	return NULL;
}

/* A file whose header and size are the cartridge's (its SHA-1 still to be checked) */
static bool base_like(const char *path, const RomHack *hack, uint8_t head[HEAD]) {
	return rom_file_head(path, head, HEAD) == GBA_ROM_SIZE && !memcmp(rom_code(head), hack->code, 4);
}

/* The first cartridge in `patch`'s folder: its header into `head`, or, where `out` is given, the whole of it, unmodified */
static bool base_in_folder(const char *patch, const RomHack *hack, uint8_t head[HEAD], uint8_t *out) {
	char dir[1024], path[1300], hex[41];
	snprintf(dir, sizeof dir, "%s", patch);
	char *slash = strrchr(dir, '/'), *back = strrchr(dir, '\\');
	if (back > slash) slash = back;
	if (slash) slash[1] = 0;
	else snprintf(dir, sizeof dir, "./");
	DIR *d = opendir(dir);
	struct dirent *e;
	bool found = false;
	while (d && !found && (e = readdir(d))) {
		if (e->d_name[0] == '.' || !rom_file_ours(e->d_name) || rom_patch_name(e->d_name)) continue;
		snprintf(path, sizeof path, "%s%s", dir, e->d_name);
		if (!base_like(path, hack, head)) continue;
		if (out) {
			if (!rom_file_read(path, out, GBA_ROM_SIZE)) continue;
			sha1_hex(out, GBA_ROM_SIZE, hex);
		}
		found = !out || !strcmp(hex, rom_edition(hack->code)->sha1);
	}
	if (d) closedir(d);
	return found;
}

/* ... or in the folder of the BN6 that is in, a hack: a patch comes from anywhere */
static bool base_beside(const char *patch, const RomHack *hack, uint8_t head[HEAD], uint8_t *out) {
	return base_in_folder(patch, hack, head, out) || (R.path[0] && base_in_folder(R.path, hack, head, out));
}

bool rom_patch_cartridge(const char *path, const RomHack *hack, uint8_t *out) {
	uint8_t head[HEAD];
	if (!base_in) return base_beside(path, hack, head, out);
	memcpy(out, base_in, GBA_ROM_SIZE);
	return true;
}

long rom_patch_head(const char *path, uint8_t *head, size_t n) {
	const RomHack *hack = rom_patch_of(path);
	uint8_t base[HEAD];
	if (!hack) return ROM_FILE_UNKNOWN;
	/* (a hack keeps its cartridge's header) */
	if (base_in) memcpy(base, base_in, sizeof base);
	else if (!base_beside(path, hack, base, NULL)) return ROM_FILE_NO_BASE;
	memset(head, 0, n);
	memcpy(head, base, n < sizeof base ? n : sizeof base);
	return (long)hack->size;
}

/* The file's byte that tells two hacks of one size apart, -1 where it cannot be read */
static int mark_of(const char *path, size_t size) {
	if (rom_file_zipped(path)) {
		uint8_t *whole = malloc(size);
		int mark = whole && rom_file_read(path, whole, size) ? whole[ROM_HACK_MARK] : -1;
		free(whole);
		return mark;
	}
	FILE *f = fopen(path, "rb");
	int mark = f && !fseek(f, ROM_HACK_MARK, SEEK_SET) ? fgetc(f) : -1;
	if (f) fclose(f);
	return mark;
}

const RomHack *rom_patch_hack(const char *path, const uint8_t *head, long size) {
	if (rom_patch_name(path)) return rom_patch_of(path);
	return rom_hack_of(rom_code(head), size, -1) ? rom_hack_of(rom_code(head), size, mark_of(path, (size_t)size)) : NULL;
}

/* `n` bytes of a record at `at`, false past the end of `size` */
static bool record(FILE *f, uint8_t *out, size_t size, size_t at, size_t n) {
	uint8_t run[3];
	if (n) return at + n <= size && fread(out + at, 1, n, f) == n;
	if (fread(run, 1, sizeof run, f) != sizeof run) return false;
	n = (size_t)(run[0] << 8 | run[1]);
	if (at + n > size) return false;
	memset(out + at, run[2], n);
	return true;
}

static bool apply(FILE *f, uint8_t *out, size_t size) {
	uint8_t r[5];
	if (fread(r, 1, 5, f) != 5 || memcmp(r, "PATCH", 5)) return false;
	while (fread(r, 1, 3, f) == 3) {
		if (!memcmp(r, "EOF", 3)) return true;
		if (fread(r + 3, 1, 2, f) != 2) return false;
		if (!record(f, out, size, (size_t)(r[0] << 16 | r[1] << 8 | r[2]), (size_t)(r[3] << 8 | r[4]))) return false;
	}
	return false;
}

/* (its reader checks the whole against the hack's SHA-1, as it does a file's) */
bool rom_patch_read(const char *path, uint8_t *out, size_t n) {
	const RomHack *hack = rom_patch_of(path);
	if (!hack || n != hack->size || !rom_patch_cartridge(path, hack, out)) return false;
	memset(out + GBA_ROM_SIZE, 0, n - GBA_ROM_SIZE);
	FILE *f = fopen(path, "rb");
	bool ok = f && apply(f, out, n);
	if (f) fclose(f);
	return ok;
}
