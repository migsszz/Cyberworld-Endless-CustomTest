/* status_name.h */
#include "status_name.h"

#include <ctype.h>
#include <stdint.h>
#include <string.h>

#include "bn6.h"
#include "bn6_map.h"
#include "diver_name.h"
#include "emu.h"
#include "pixfont.h"
#include "rom_hack_parts.h"

#define TILE 32
#define TILES 0x06000000u     /* BG1's: character block 0 */
#define MAP BN6_BG1_SCREEN    /* ... its map as the game holds it, copied up each frame, the heading in its first two rows, a tile a letter across */
#define COLS 9                /* ... from its second column: MEGA MAN's eight, and the blank after them */
#define FIRST 0x3E0           /* tiles the screen has no use for, the field's under the PET, which it loads again as it closes */
#define INK 4
#define SHADE 3
#define TOP 4                 /* the letters' first row in the heading's sixteen */
#define W (8 * COLS)

/* The heading up: M, E and G alike above, A, a blank, and MAN */
static bool headed(void) {
	static const uint16_t word[8] = { 3, 4, 4, 5, 2, 3, 5, 6 };
	for (uint32_t i = 0; i < 8; ++i)
		if ((emu_read16(MAP + 2 * (i + 1)) & 0x3FF) != word[i]) return false;
	return true;
}

static void dot(uint8_t px[16][W], int x, int y, uint8_t c) {
	if (x < W && y < 14 && px[y][x] != INK) px[y][x] = c;
}

static int wide(const char *s, size_t n) {
	int x = 2;
	for (size_t i = 0; i < n; ++i) x += pixfont_letter(toupper((unsigned char)s[i]))->w + 2;
	return x;
}

/* `s` in the heading's capitals, each struck twice: without its MegaMan where it is too long, then as far as it fits */
static void letters(uint8_t px[16][W], const char *s) {
	size_t n = strlen(s), kin = sizeof "MegaMan" - 1;
	if (wide(s, n) > W && n > kin && !strcmp(s + n - kin, "MegaMan")) n -= kin;
	while (n && wide(s, n) > W) --n;
	for (int x = 2; n; --n, ++s) {
		const PixLetter *l = pixfont_letter(toupper((unsigned char)*s));
		for (int y = 0; y < PIXFONT_CAP; ++y)
			for (int k = 0; k <= l->w; ++k) {
				if (!((l->row[y] | l->row[y] << 1) >> k & 1)) continue;
				px[TOP + y][x + k] = INK;
				dot(px, x + k + 1, TOP + y, SHADE);
				dot(px, x + k, TOP + y + 1, SHADE);
				dot(px, x + k + 1, TOP + y + 1, SHADE);
			}
		x += l->w + 2;
	}
}

static void put(void) {
	uint8_t px[16][W], none[2][TILE];
	for (uint32_t i = 0; i < TILE; ++i) {   /* the heading's own blank, above and below */
		none[0][i] = emu_read8(TILES + 2 * TILE + i);
		none[1][i] = emu_read8(TILES + 0x11 * TILE + i);
	}
	for (int y = 0; y < 16; ++y)
		for (int x = 0; x < W; ++x) px[y][x] = (uint8_t)(none[y / 8][y % 8 * 4 + x % 8 / 2] >> (x & 1 ? 4 : 0) & 15);
	letters(px, diver_name());
	for (uint32_t i = 0; i < 2 * COLS; ++i) {
		uint32_t r = i / COLS, c = i % COLS, at = MAP + 2 * (32 * r + c + 1);
		uint8_t tile[TILE], entry[2];
		for (uint32_t y = 0; y < 8; ++y)
			for (uint32_t x = 0; x < 8; x += 2) tile[y * 4 + x / 2] = (uint8_t)(px[r * 8 + y][c * 8 + x] | px[r * 8 + y][c * 8 + x + 1] << 4);
		emu_write(TILES + (FIRST + i) * TILE, tile, sizeof tile);
		uint16_t e = (uint16_t)((emu_read16(at) & ~0x3FF) | (FIRST + i));
		entry[0] = (uint8_t)e;
		entry[1] = (uint8_t)(e >> 8);
		emu_write(at, entry, sizeof entry);
	}
}

void status_name_update(bool named) {
	if (!named || !rom_hack_with(HACK_UI) || emu_read8(emu_read32(BN6_TOOLKIT)) != BN6_MODE_SUBMENU) return;
	if (emu_read8(emu_read32(BN6_TOOLKIT + BN6_TOOLKIT_SUBMENU)) == BN6_SUBMENU_STATUS && headed()) put();
}
