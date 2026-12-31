/* The two guest cartridges' jack-in frames. Only the chosen one is read,
 * while the plug is thrown. The DS view omits these files, and gpSP
 * reuses this part of BN4. Read the verified cartridge through rom_file,
 * including in a ZIP. A short read leaves BN6's own tunnel in place. */
#include "jack_in_native.h"

#include <stdlib.h>
#include <string.h>

#include "bn4_music.h"
#include "bn5_ds.h"
#include "bytes.h"
#include "cel.h"
#include "jack_in_art.h"
#include "rom.h"
#include "rom_file.h"

enum { FOUR = 4, FIVE = 17, PIXELS = EMU_W * EMU_H, CELLS = CEL_W * CEL_H / 64 };
typedef struct {
	uint32_t palette[256];
	uint8_t pixels[PIXELS];
} Frame;

struct JackFilm {
	int count;
	Frame frame[];
};

/* Read only the chunks covering a byte range. The DS file table precedes
 * the cels, so the callback can select their chunks in the same pass. */
typedef struct {
	uint32_t off, begin, end, fnt, names, fat, fat_end;
	uint8_t wanted[BN5_DS_SIZE / ROM_FILE_CHUNK];
	uint8_t *index, *data;
	const uint8_t *files;
} Read;

static uint8_t *want(Read *r, uint32_t begin, uint32_t end, uint32_t limit) {
	if (begin < r->off || end <= begin || end > BN5_DS_SIZE || end - begin > limit) return NULL;
	/* Keep the old range intact if the next buffer won't fit. */
	uint8_t *buffer = malloc(end - begin);
	if (!buffer) return NULL;
	r->begin = begin;
	r->end = end;
	for (uint32_t i = begin / ROM_FILE_CHUNK; i <= (end - 1) / ROM_FILE_CHUNK; ++i) r->wanted[i] = 1;
	return buffer;
}

/* Find the first palette by name, independently of the edition's file
 * numbers. Each directory gives the file number of its first leaf. */
static int first_file(const uint8_t *names, uint32_t size) {
	static const char name[] = "b_plug00.clt";
	if (size < BN5_DS_RECORD_SIZE) return -1;
	unsigned dirs = get16(names + 6);
	if (dirs > size / BN5_DS_RECORD_SIZE) return -1;
	for (unsigned i = 0; i < dirs; ++i) {
		const uint8_t *dir = names + i * BN5_DS_RECORD_SIZE;
		uint32_t pos = get32(dir);
		int id = get16(dir + 4);
		while (pos < size && names[pos]) {
			unsigned head = names[pos++], n = head & 127;
			if (n > size - pos) return -1;
			if (head & 128) pos += 2;
			else {
				if (n == sizeof name - 1 && !memcmp(names + pos, name, n)) return id;
				++id;
			}
			pos += n;
		}
	}
	return -1;
}

enum { TRIPLE = 3 * BN5_DS_RECORD_SIZE };
static void select_cels(Read *r) {
	int first = first_file(r->index, r->names);
	if (first < 0 || (uint32_t)first * BN5_DS_RECORD_SIZE + FIVE * TRIPLE > r->fat_end - r->fat) return;
	r->files = r->index + (r->fat - r->fnt) + (uint32_t)first * BN5_DS_RECORD_SIZE;
	uint32_t start = get32(r->files), end = get32(r->files + FIVE * TRIPLE - 4);
	r->data = want(r, start, end, FIVE * (CEL_W * CEL_H + 4096u));
}

static void receive(void *ctx, const uint8_t *data, size_t n) {
	Read *r = ctx;
	uint32_t at = r->off;
	r->off += (uint32_t)n;
	if (!data) return;
	if (!at && !r->data) {
		r->fnt = get32(data + BN5_DS_FNT);
		r->names = get32(data + BN5_DS_FNT_SIZE);
		r->fat = get32(data + BN5_DS_FAT);
		r->fat_end = r->fat + get32(data + BN5_DS_FAT_SIZE);
		if (r->fat > r->fnt && r->fat_end > r->fat && r->names <= r->fat - r->fnt)
			r->index = want(r, r->fnt, r->fat_end, 4 * ROM_FILE_CHUNK);
		return;
	}
	uint8_t *out = r->data ? r->data : r->index;
	uint32_t from = at > r->begin ? at : r->begin, to = r->off < r->end ? r->off : r->end;
	if (!out || to <= from) return;
	memcpy(out + (from - r->begin), data + (from - at), to - from);
	if (!r->data && to == r->fat_end) select_cels(r);
}

/* The DS files are a plain palette, plain 8-bit tiles (despite the
 * filename) and a compressed 32 by 24 map with tiles numbered from 1.
 * Take the central 30 by 20 cells at their own resolution. */
static bool ds_frame(Frame *f, const Read *r, int frame) {
	const uint8_t *file = r->files + frame * TRIPLE;
	uint32_t at[3], bytes[3];
	for (int k = 0; k < 3; ++k, file += BN5_DS_RECORD_SIZE) {
		uint32_t start = get32(file), end = get32(file + 4);
		if (start < r->begin || end <= start || end > r->end) return false;
		at[k] = start - r->begin;
		bytes[k] = end - start;
	}
	if (bytes[0] != 512 || bytes[1] % 64 || bytes[2] < 4 || get32(r->data + at[2]) != ((CELLS * 2u) << 8 | 0x10)) return false;
	uint8_t *map = lz77_decompress(r->data + at[2], bytes[2], NULL);
	if (!map) return false;
	for (int i = 0; i < 256; ++i) f->palette[i] = from_555(get16(r->data + at[0] + i * 2));
	bool ok = true;
	for (int i = 0; i < PIXELS / 64; ++i) {
		int y = i / (EMU_W / 8), x = i % (EMU_W / 8);
		unsigned cell = get16(map + 2 * ((y + 2) * (CEL_W / 8) + x + 1));
		unsigned tile = cell & 1023, flip = (cell & 1024 ? 7 : 0) | (cell & 2048 ? 56 : 0);
		if (!tile || tile > bytes[1] / 64) { ok = false; break; }
		const uint8_t *src = r->data + at[1] + (tile - 1) * 64;
		uint8_t *dst = f->pixels + 8 * (y * EMU_W + x);
		for (unsigned j = 0; j < 64; ++j) dst[(j >> 3) * EMU_W + (j & 7)] = src[j ^ flip];
	}
	free(map);
	return ok;
}

/* Mode BN4_MODE_JACK_IN cycles four palettes and four word-aligned LZ
 * streams. The two character blocks use the same row-major arrangement. */
static bool gba_frames(JackFilm *film, const Read *r) {
	const uint8_t *d = r->data;
	size_t n = r->end - r->begin, at = BN4_JACK_TILES - r->begin - 4096;
	const unsigned header = (PIXELS / 2u) << 8 | 0x10;
	while (at < BN4_JACK_TILES - r->begin + 4096 && get32(d + at) != header) at += 4;
	if (at < FOUR * 32 || at >= BN4_JACK_TILES - r->begin + 4096) return false;
	size_t pal = at - FOUR * 32;
	for (int i = 0; i < FOUR; ++i) {
		if (at + 4 > n || get32(d + at) != header) return false;
		size_t span = lz77_span(d + at, n - at);
		uint8_t *tiles = span ? lz77_decompress(d + at, span, NULL) : NULL;
		if (!tiles) return false;
		Frame *f = &film->frame[i];
		for (int c = 0; c < 16; ++c) f->palette[c] = from_555(get16(d + pal + 2 * c));
		for (int j = 0; j < PIXELS; ++j) {
			int x = j % EMU_W, y = j / EMU_W;
			int k = ((y / 8) * (EMU_W / 8) + x / 8) * 32 + (y % 8) * 4 + x % 8 / 2;
			f->pixels[j] = (uint8_t)(tiles[k] >> ((x & 1) * 4) & 15);
		}
		free(tiles);
		at += (span + 3) & ~(size_t)3;
		pal += 32;
	}
	return true;
}

JackFilm *jack_film_read(JackStyle style) {
	bool ds = style == JACK_BN5;
	int id = ds ? XROM_BN5_DS_US : XROM_BN4_RED_SUN_US;
	if ((!ds && style != JACK_BN4) || !xrom_loaded(id)) return NULL;
	Read r = { 0 };
	if (ds) r.wanted[0] = 1;
	else {
		uint32_t start = BN4_JACK_TILES - 8192;
		r.data = want(&r, start, start + 3 * ROM_FILE_CHUNK, 3 * ROM_FILE_CHUNK);
		if (!r.data) return NULL;
	}
	bool ok = rom_file_chunks(XR[id].path, ds ? BN5_DS_SIZE : GBA_ROM_SIZE, r.wanted, receive, &r) && r.data;
	int count = ds ? FIVE : FOUR;
	JackFilm *film = ok ? malloc(sizeof *film + (size_t)count * sizeof(Frame)) : NULL;
	if (film) {
		film->count = count;
		if (!ds) ok = gba_frames(film, &r);
		else for (int i = 0; ok && i < count; ++i) ok = ds_frame(&film->frame[i], &r, i);
		if (!ok) { free(film); film = NULL; }
	}
	free(r.index);
	free(r.data);
	return film;
}

void jack_film_draw(const JackFilm *film, int frame, uint32_t *picture) {
	int index = film->count == FOUR ? (frame - 1) % FOUR : (frame - 1) * FIVE / JACK_FRAMES;
	if ((unsigned)index >= (unsigned)film->count) return;
	const Frame *f = &film->frame[index];
	for (int i = 0; i < PIXELS; ++i) picture[i] = f->palette[f->pixels[i]];
}
