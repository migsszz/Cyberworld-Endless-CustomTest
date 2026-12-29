/* custom_below.h. BN6 draws the window on BG3, whose map holds it in
 * columns 0 to 14, MegaMan's HP beside it in 15 to 20 and the foes' names
 * in 22 to 30; the window slides in as BG3's scroll falls from 120 to 0,
 * and the HP goes with it. SELECT, which hides the window, scrolls it back
 * out: the HP stands at the picture's left again, as in the fight. So the
 * game's screen gets that view, the names left where they were, and the
 * second screen BG3's window with the sprites on it, all of priority 1
 * (docs/rom/battle.md, The Custom screen's window).
 *
 * The 3DS draws one picture of the GBA's in a frame and has room for no
 * second: while the Custom screen runs, the core's frames go without its
 * picture (custom_below_how) and every one's is drawn here instead. */
#include "custom_below.h"

#include <stdlib.h>
#include <string.h>

#include "bn6_custom.h"
#include "display.h"
#include "emu.h"
#include "emu_redraw.h"

static struct Below {
	EmuVideo mem;    /* the frame's memory, its map, sprites and registers the game's screen's */
	_Alignas(4) uint8_t map[BN6_WINDOW_MAP_COLS * BN6_WINDOW_MAP_ROWS * 2], oam[0x400], io[0x60];   /* ... and the window's own */
	bool choosing;   /* the last frame was the Custom screen's, with the window to go below */
	bool up, whole;  /* ... it is there; it stands open, not sliding */
} *B;

static int get(const uint8_t *p) { return p[0] | p[1] << 8; }
static void put(uint8_t *p, int v) { p[0] = (uint8_t)v; p[1] = (uint8_t)(v >> 8); }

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

/* ... and for the window's own picture: BG3, the window's columns alone,
 * and its sprites */
static void window_parts(struct Below *b, int width) {
	memcpy(b->map, bg3_map(&b->mem), sizeof b->map);
	memcpy(b->oam, b->mem.oam, sizeof b->oam);
	memcpy(b->io, b->mem.io, sizeof b->io);
	for (int r = 0; r < BN6_WINDOW_MAP_ROWS; ++r) memset(cell(b->map, BN6_WINDOW_COLS, r), 0, (BN6_WINDOW_MAP_COLS - BN6_WINDOW_COLS) * 2);
	sprites(b->oam, width, true);
}

/* A battle of the run's on its Custom screen (a NetBattle runs on cores of its own) */
static bool choosing(void) { return emu_read8(BN6_GAMESTATE) == BN6_SUB_BATTLE && emu_read8(BN6_BATTLE_PHASE) == BN6_PHASE_CUSTOM; }

unsigned custom_below_how(void) { return B && B->choosing ? EMU_FRAME_COVERED : 0; }

void custom_below_frame(void) {
	/* (this frame ran without the core's picture: it is drawn here, whatever it shows) */
	const bool ours = B && B->choosing && !emu_video_drawn();
	if (B) B->choosing = B->up = false;
	const bool now = display_chips_below() && choosing();
	if ((!now && !ours) || (!B && !(B = calloc(1, sizeof *B))) || !emu_redraw_take(&B->mem)) return;
	B->choosing = now;
	int shake = 0, width = now ? window_width(&B->mem, &shake) : 0;
	if (width) {
		window_parts(B, width);
		field_parts(&B->mem, width, shake);
		B->up = true;
		B->whole = width == CUSTOM_BELOW_W;
	} else if (!ours) return;
	emu_redraw_show(&B->mem);
}

bool custom_below_up(void) { return B && B->up; }
bool custom_below_slides(void) { return B && B->up && !B->whole; }
bool custom_below_coming(void) { return display_chips_below() && !custom_below_up() && choosing() && emu_read8(BN6_CUSTOM_MODE) == BN6_MODE_SLIDING; }

void custom_below_describe(FILE *f) {
	fprintf(f, "corepicture %s\n", emu_video_drawn() ? "drawn" : "covered");
	if (!choosing()) return;
	fprintf(f, "chipwindow %s\nchipcursor %d\n", custom_below_up() ? "second" : emu_read8(BN6_CUSTOM_WINDOW) ? "main" : "hidden", emu_read8(BN6_CUSTOM_CURSOR));
}

bool custom_below_window(CustomWindow *out) {
	if (!custom_below_up()) return false;
	*out = (CustomWindow){ B->mem.vram, B->mem.pal, B->map, B->oam, B->io };
	return true;
}
