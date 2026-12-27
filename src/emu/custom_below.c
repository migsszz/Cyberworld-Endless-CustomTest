/* custom_below.h. BN6 draws the window on BG3, whose map holds it in
 * columns 0 to 14, MegaMan's HP beside it in 15 to 20 and the foes' names
 * in 22 to 30; the window slides in as BG3's scroll falls from 120 to 0,
 * and the HP goes with it. SELECT, which hides the window, scrolls it back
 * out: the HP stands at the picture's left again, as in the fight. So the
 * game's screen gets that view, the names left where they were, and the
 * second screen BG3's window with the sprites on it, all of priority 1
 * (docs/rom/battle.md, The Custom screen's window). */
#include "custom_below.h"

#include <stdlib.h>
#include <string.h>

#include "bn6_custom.h"
#include "display.h"
#include "emu.h"
#include "emu_redraw.h"

/* What the two pictures have each in a version of its own: BG3's map, the
 * sprites and the display's registers */
typedef struct { uint8_t map[BN6_WINDOW_MAP_COLS * BN6_WINDOW_MAP_ROWS * 2], oam[0x400], io[0x60]; } Parts;

static struct Below {
	EmuVideo mem;       /* the frame's memory, its parts the game's screen's */
	Parts window;       /* ... and the window's own, in their place while it is drawn */
	uint32_t top[EMU_W * EMU_H], below[EMU_W * EMU_H];
	bool up, drawn;     /* the last frame's window is below; `below` has its picture */
	bool whole;         /* ... it stands open, not sliding */
} *B;

static int get(const uint8_t *p) { return p[0] | p[1] << 8; }
static void put(uint8_t *p, int v) { p[0] = (uint8_t)v; p[1] = (uint8_t)(v >> 8); }

#define DISPCNT 0x00
#define BG3CNT  0x0E
#define BG3HOFS 0x1C

static uint8_t *bg3_map(EmuVideo *v) { return v->vram + (get(v->io + BG3CNT) >> 8 & 31) * 0x800; }
static uint8_t *cell(uint8_t *map, int col, int row) { return map + (row * BN6_WINDOW_MAP_COLS + col) * 2; }

/* How much of the window BG3 shows, 0 none: BN6's own number for it
 * (BN6_CUSTOM_WINDOW) is a frame ahead of the picture. The scroll is 0
 * with no window too, whose right edge, in the map while any of it shows,
 * tells the two apart. `shake`, where it stands open, is how far Beast Out
 * throws it to the left of its place. */
static int window_width(EmuVideo *v, int *shake) {
	int hofs = get(v->io + BG3HOFS) & 0x1FF, w = CUSTOM_BELOW_W - (hofs >= 256 ? hofs - 512 : hofs);
	*shake = 0;
	if (w <= 0 || w >= CUSTOM_BELOW_W + BN6_WINDOW_STEP || !get(cell(bg3_map(v), BN6_WINDOW_COLS - 1, BN6_WINDOW_EDGE_ROW))) return 0;
	if (w > CUSTOM_BELOW_W - BN6_WINDOW_STEP) { *shake = CUSTOM_BELOW_W - w; return CUSTOM_BELOW_W; }
	return w;
}

/* The sprites on the window hidden, or with `window` all the others; the
 * mood's moved with the HP, `width` to the left */
static void sprites(uint8_t *oam, int width, bool window) {
	for (uint8_t *o = oam; o < oam + 0x400; o += 8) {
		int a = get(o), b = get(o + 2), c = get(o + 4);
		if ((a >> 8 & 3) == 2) continue;   /* (hidden already) */
		int x = b & 0x1FF, tile = c & 0x3FF;
		if (x >= 256) x -= 512;
		bool on = (c >> 10 & 3) == BN6_WINDOW_PRIORITY && x < width;
		if (on != window) { put(o, (a & ~0x300) | 0x200); continue; }
		if (!window && c >> 12 == BN6_MOOD_PALETTE && (tile == BN6_MOOD_TILE_LEFT || tile == BN6_MOOD_TILE_RIGHT))
			put(o + 2, (b & ~0x1FF) | ((x - width) & 0x1FF));
	}
}

/* The memory's parts for the game's screen: the window off BG3, the HP
 * where SELECT's view and the fight have it */
static void field_parts(EmuVideo *v, int width, int shake) {
	uint8_t *map = bg3_map(v);
	for (int r = 0; r < BN6_WINDOW_MAP_ROWS; ++r) {
		memset(cell(map, 0, r), 0, BN6_WINDOW_COLS * 2);
		memcpy(cell(map, 0, r), cell(map, BN6_WINDOW_COLS, r), BN6_WINDOW_HP_COLS * 2);
		memset(cell(map, BN6_WINDOW_COLS, r), 0, BN6_WINDOW_HP_COLS * 2);
	}
	put(v->io + BG3HOFS, shake & 0x1FF);
	sprites(v->oam, width, false);
}

/* ... and for the window's own picture: BG3 and its sprites alone, the
 * window's columns alone */
static void window_parts(Parts *p, EmuVideo *v, int width) {
	memcpy(p->map, bg3_map(v), sizeof p->map);
	memcpy(p->oam, v->oam, sizeof p->oam);
	memcpy(p->io, v->io, sizeof p->io);
	for (int r = 0; r < BN6_WINDOW_MAP_ROWS; ++r) memset(cell(p->map, BN6_WINDOW_COLS, r), 0, (BN6_WINDOW_MAP_COLS - BN6_WINDOW_COLS) * 2);
	/* (the backgrounds' bits but BG3's, and the GBA's own windows, off) */
	put(p->io + DISPCNT, (get(p->io + DISPCNT) & 0x00FF) | 0x1800);
	sprites(p->oam, width, true);
}

static void trade(uint8_t *a, uint8_t *b, size_t n) {
	for (size_t i = 0; i < n; ++i) { uint8_t t = a[i]; a[i] = b[i]; b[i] = t; }
}

/* the memory's parts and the window's own in each other's place */
static void trade_parts(void) {
	trade(bg3_map(&B->mem), B->window.map, sizeof B->window.map);
	trade(B->mem.oam, B->window.oam, sizeof B->window.oam);
	trade(B->mem.io, B->window.io, sizeof B->window.io);
}

/* A battle of the run's on its Custom screen (a NetBattle runs on cores of its own) */
static bool choosing(void) { return emu_read8(BN6_GAMESTATE) == BN6_SUB_BATTLE && emu_read8(BN6_BATTLE_PHASE) == BN6_PHASE_CUSTOM; }

void custom_below_frame(void) {
	if (B) B->up = false;
	if (!display_chips_below() || !choosing() || (!B && !(B = calloc(1, sizeof *B))) || !emu_redraw_take(&B->mem)) return;
	int shake, width = window_width(&B->mem, &shake);
	if (!width) return;
	window_parts(&B->window, &B->mem, width);
	field_parts(&B->mem, width, shake);
	if (!emu_redraw(&B->mem, B->top)) return;
	emu_redraw_show(B->top, &B->mem);
	B->up = true;
	B->drawn = false;
	B->whole = width == CUSTOM_BELOW_W;
}

bool custom_below_up(void) { return B && B->up; }
bool custom_below_slides(void) { return B && B->up && !B->whole; }

void custom_below_describe(FILE *f) {
	if (!choosing()) return;
	fprintf(f, "chipwindow %s\nchipcursor %d\n", custom_below_up() ? "second" : emu_read8(BN6_CUSTOM_WINDOW) ? "main" : "hidden", emu_read8(BN6_CUSTOM_CURSOR));
}

const uint32_t *custom_below_picture(void) {
	if (!custom_below_up()) return NULL;
	if (!B->drawn) {
		trade_parts();
		B->drawn = emu_redraw(&B->mem, B->below);
		trade_parts();
	}
	return B->drawn ? B->below : NULL;
}
