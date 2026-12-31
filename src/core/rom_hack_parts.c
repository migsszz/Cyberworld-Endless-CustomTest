/* rom_hack_parts.h. The hack changes its cartridge in place and puts what it
 * adds past the cartridge's 8 MB, which only its own code, tables and words
 * reach: what stands there stays, and a part is put back by the cartridge's
 * bytes in the places the hack's map gives it (RomHack.map). */
#include "rom_hack_parts.h"

#include <dirent.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "rom.h"
#include "rom_file.h"
#include "rom_patch.h"

#define HEAD 0xB0

static unsigned wanted = HACK_ALL;

unsigned rom_hack_wanted(void) { return wanted; }

void rom_hack_want(HackPart part, bool on) { wanted = on ? wanted | 1u << part : wanted & ~(1u << part); }

const char *rom_hack_part_key(HackPart part) {
	static const char *const keys[HACK_PARTS] = { "addon_sprites", "addon_sounds", "addon_music", "addon_ui", "addon_mechanics", "addon_crosses" };
	return keys[part];
}

const RomHack *rom_hack_with(HackPart part) {
	return R.layout && R.layout->hack && R.layout->hack_parts & 1u << part ? R.layout->hack : NULL;
}

const RomHack *rom_hack_with_code(void) {
	const RomHack *hack = rom_hack_with(HACK_MECHANICS);
	return hack ? hack : rom_hack_with(HACK_CROSSES);
}

/* ---- the Crosses' rows ---- */

static uint8_t rows[2][ROM_HACK_ROWS_SIZE];
static bool rows_kept[2];

void rom_hack_rows_keep(const uint8_t *hack, const uint8_t *cartridge) {
	const uint8_t *of[2] = { hack, cartridge };
	for (int i = 0; i < 2; ++i)
		if ((rows_kept[i] = of[i] != NULL)) memcpy(rows[i], of[i] + ROM_HACK_ROWS, sizeof rows[i]);
}

const uint8_t *rom_hack_rows(bool cartridge) { return rows_kept[cartridge] ? rows[cartridge] : NULL; }

/* ---- the songs' table ---- */

#define SONG_ROW 8        /* a song's header, then its player's number twice */
#define SONGS 474
#define PLAYER_MUSIC 31

static uint32_t word_at(const uint8_t *p) { return (uint32_t)p[0] | (uint32_t)p[1] << 8 | (uint32_t)p[2] << 16 | (uint32_t)p[3] << 24; }

/* The parts a row plays with, a bit each: a sound the hack's own code plays (RomHack.sounds) goes with any of its code */
static unsigned song_parts(const RomHack *hack, const uint8_t *row, int song) {
	for (const uint16_t *own = hack->sounds; *own; ++own)
		if (*own == song) return 1u << HACK_MECHANICS | 1u << HACK_CROSSES;
	return 1u << (row[4] == PLAYER_MUSIC ? HACK_MUSIC : HACK_SOUNDS);
}

static void songs_back(uint8_t *at, const uint8_t *cartridge, const RomHack *hack, unsigned parts) {
	for (int s = 0; s < SONGS; ++s, at += SONG_ROW, cartridge += SONG_ROW)
		if (!(parts & song_parts(hack, at, s))) memcpy(at, cartridge, SONG_ROW);
}

/* ---- the sprites' lists ---- */

#define BUS 0x08000000u
#define COMPRESSED 0x80000000u
#define ANIMS_MOST 0x4000u   /* (far past the longest table of them) */

/* The animations of the sprite a list's word names: as many as its table of
 * offsets has before the first thing one of them points at; 0 for no sprite */
static int animations(const uint8_t *rom, uint32_t word) {
	uint32_t at = (word & ~COMPRESSED) - BUS, least = ANIMS_MOST;
	uint8_t *open = NULL;
	if (at >= ROM_SIZE) return 0;
	const uint8_t *p = rom + at;
	size_t len = ROM_SIZE - at;
	/* (compressed, a word of its length is ahead of its header) */
	if (word & COMPRESSED) p = open = lz77_decompress(rom + at, ROM_SIZE - at, &len);
	uint32_t head = open ? 8 : 4, n = 0;
	while (p && 4 * n < least && head + 4 * n + 4 <= len) {
		uint32_t off = word_at(p + head + 4 * n++);
		if (off < least) least = off;
	}
	free(open);
	return (int)n;
}

static bool within(const RomHackRange *r, uint32_t at) {
	for (; r && r->end; ++r)
		if (at >= r->from && at < r->end) return true;
	return false;
}

static int sprite_animations(const uint8_t *rom, uint32_t at, const RomHack *hack) {
	uint32_t word = word_at(rom + at);
	return word == hack->sprite_none ? 0 : animations(rom, word);
}

/* The lists' words where the sprites and the code are not all one ROM's: `look`'s wherever the code of
 * `other` that asks for them is served by it. Where each game's code asks for one, the fuller does */
static void sprites_mix(uint8_t *data, const uint8_t *own, const uint8_t *cartridge, const RomHack *hack, unsigned parts) {
	bool sprites = parts & 1u << HACK_SPRITES, code = parts & 1u << HACK_MECHANICS, crosses = parts & 1u << HACK_CROSSES;
	const uint8_t *look = sprites ? own : cartridge, *other = sprites ? cartridge : own;
	for (uint32_t at = hack->sprites_first; at < hack->sprites_end; at += 4) {
		/* (whether a move of the ROM the look is not from asks for it) */
		bool asked = code != sprites || (crosses != sprites && within(hack->cross_sprites, at));
		bool fits = !asked || word_at(look + at) == word_at(other + at) || sprite_animations(look, at, hack) >= sprite_animations(other, at, hack);
		bool worn = crosses && within(hack->cross_worn, at);
		memcpy(data + at, (worn ? own : fits ? look : other) + at, 4);
	}
}

bool rom_hack_mix(uint8_t *data, const uint8_t *cartridge, const RomHack *hack, unsigned parts) {
	bool sprites = parts & 1u << HACK_SPRITES;
	uint8_t *own = NULL;
	if (sprites != !!(parts & 1u << HACK_MECHANICS) || sprites != !!(parts & 1u << HACK_CROSSES)) {
		if (!(own = malloc(ROM_SIZE))) return false;
		memcpy(own, data, ROM_SIZE);
	}
	uint32_t from = 0;
	for (const RomHackSpan *s = hack->map; s->end; from = s++->end) {
		if (s->part == HACK_SPAN_SONGS) songs_back(data + from, cartridge + from, hack, parts);
		else if (s->part < HACK_PARTS && !(parts & 1u << s->part)) memcpy(data + from, cartridge + from, s->end - from);
	}
	if (own) sprites_mix(data, own, cartridge, hack, parts);
	free(own);
	return true;
}

/* ---- the folder ---- */

static unsigned bit_of(const RomHack *hack) {
	for (int i = 0; hack && rom_hack_at(i); ++i)
		if (rom_hack_at(i) == hack) return 1u << i;
	return 0;
}

/* `take` on each of the files beside `beside` that may be a ROM, until it is done */
static void files_beside(const char *beside, bool (*take)(const char *path, void *user), void *user) {
	char dir[1024], path[1300];
	snprintf(dir, sizeof dir, "%s", beside);
	char *slash = strrchr(dir, '/'), *back = strrchr(dir, '\\');
	if (back > slash) slash = back;
	if (slash) slash[1] = 0;
	else snprintf(dir, sizeof dir, "./");
	DIR *d = opendir(dir);
	struct dirent *e;
	bool done = false;
	while (d && !done && (e = readdir(d))) {
		if (e->d_name[0] == '.' || !rom_file_ours(e->d_name)) continue;
		snprintf(path, sizeof path, "%s%s", dir, e->d_name);
		done = take(path, user);
	}
	if (d) closedir(d);
}

/* The known hack the file is, NULL for another; its header in `head` where it has one */
static const RomHack *hack_at(const char *path, uint8_t head[HEAD], long *size) {
	*size = rom_file_head(path, head, HEAD);
	return *size < HEAD ? NULL : rom_patch_hack(path, head, *size);
}

static bool looked(const char *path, void *user) {
	HackFound *f = user;
	uint8_t head[HEAD];
	long size;
	const RomHack *hack = hack_at(path, head, &size);
	if (hack) f->hacks |= bit_of(hack);
	else if (size == GBA_ROM_SIZE && !memcmp(rom_code(head), rom_hack_at(0)->code, 4)) f->cartridge = true;
	return false;
}

HackFound rom_hack_look(void) {
	HackFound f = { R.layout ? bit_of(R.layout->hack) : 0, R.layout && !R.layout->hack && R.version == ROM_BN6_GREGAR_US };
	if (rom_hack_at(0)) files_beside(R.path, looked, &f);
	return f;
}

/* ---- the other version ---- */

/* (from Beast Out's button's picture to its card's letters: rom_hack_parts.h) */
#define TWIN_FIRST 0x6E5900u
#define TWIN_END 0x72B000u
static uint8_t *twin;

static bool twin_took(const char *path, void *user) {
	const RomHack *want = user;
	uint8_t head[HEAD];
	char hex[41];
	long size;
	if (hack_at(path, head, &size) != want) return false;
	uint8_t *whole = malloc(want->size);
	if (whole && rom_file_read(path, whole, want->size)) {
		sha1_hex(whole, want->size, hex);
		if (!strcmp(hex, want->sha1) && (twin = malloc(TWIN_END - TWIN_FIRST))) memcpy(twin, whole + TWIN_FIRST, TWIN_END - TWIN_FIRST);
	}
	free(whole);
	return twin != NULL;
}

void rom_hack_twin_read(const char *path, const RomHack *hack) {
	free(twin);
	twin = NULL;
	const RomHack *other = rom_hack_twin(hack);
	if (!other) return;
	files_beside(path, twin_took, (void *)(uintptr_t)other);
	printf("rom: %s\n", twin ? "the hack's other version is beside it" : "no other version of the hack beside it");
}

bool rom_hack_twin_read_in(void) { return twin != NULL; }

const uint8_t *rom_hack_twin_at(uint32_t at, size_t n) {
	return twin && at >= TWIN_FIRST && at <= TWIN_END && n <= TWIN_END - at ? twin + (at - TWIN_FIRST) : NULL;
}
