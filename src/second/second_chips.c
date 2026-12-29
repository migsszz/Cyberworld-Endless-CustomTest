/* second_chips.h. The window stands on the left, where BN6 has it, at the
 * largest whole scale that leaves the PET's column its room: twice its size
 * on the AYN Thor's and the Retroid Pocket Duo's pictures, at its own on the
 * 3DS's. It says each chip's name, code and power itself, so the column has
 * what it does not: the chip's text, the picks by name, MegaMan's state,
 * the foes' HP (second_battle.c). The PET's header stands over them where
 * the window leaves it the height. */
#include "second_chips.h"

#include "custom_below.h"
#include "custom_touch.h"
#include "gba_layers.h"
#include "gfx.h"
#include "platform.h"
#include "second_battle.h"
#include "second_frame.h"
#include "second_state.h"

#define SIDE_LEAST 108   /* the column's least width */
#define HEAD_ROOM  30    /* the header's band and the frame's edges */
#define GAP        6

typedef struct { SDL_Rect window, side, foes; int scale, across; bool head; } Layout;

static Layout layout(int w, int h) {
	Layout l;
	l.scale = SDL_max(1, SDL_min((w - SIDE_LEAST) / CUSTOM_BELOW_W, h / CUSTOM_BELOW_H));
	int ww = CUSTOM_BELOW_W * l.scale, wh = CUSTOM_BELOW_H * l.scale;
	l.head = h - wh >= HEAD_ROOM;
	SDL_Rect b = l.head ? second_frame_rest_body(w, h) : (SDL_Rect){ 0, 0, w, h };
	/* (the 3DS's: the foes across the panel's foot, under the window) */
	bool under = l.scale == 1 && l.head;
	l.window = (SDL_Rect){ b.x + (l.head ? GAP / 2 : 0), b.y + (under ? GAP / 2 : (b.h - wh) / 2), ww, wh };
	int x = l.window.x + ww + GAP + 2;
	l.side = (SDL_Rect){ x, b.y + GAP, b.x + b.w - GAP - x, b.h - 2 * GAP };
	l.across = under ? 2 : 1;
	l.foes = under ? (SDL_Rect){ b.x + GAP / 2, b.y, b.w - GAP, b.h - GAP / 2 } : l.side;
	return l;
}

bool second_chips_up(void) { return custom_below_up(); }

bool second_chips_coming(void) { return custom_below_coming(); }

/* (x, y) of the w x h picture in the window's own pixels */
static void to_window(int w, int h, int *x, int *y) {
	Layout l = layout(w, h);
	*x = *x < l.window.x ? -1 : (*x - l.window.x) / l.scale;
	*y = *y < l.window.y ? -1 : (*y - l.window.y) / l.scale;
}

/* The window to draw: BG3 and its sprites (custom_below.h) */
static bool window_piece(GbaPiece *p) {
	CustomWindow w;
	if (!custom_below_window(&w)) return false;
	*p = (GbaPiece){ { w.vram, w.oam, w.io, w.pal, NULL }, w.map, 3, CUSTOM_BELOW_W, CUSTOM_BELOW_H };
	return true;
}

/* What each band of the window drawn last was made of (gba_piece_sums), and
 * those that are something else now, a bit each */
static uint32_t drawn_of[GBA_PIECE_BANDS];

static uint32_t window_moved(const GbaPiece *p, uint32_t now[GBA_PIECE_BANDS]) {
	uint32_t moved = 0;
	gba_piece_sums(p, now);
	for (int i = 0; i < GBA_PIECE_BANDS; ++i) moved |= (uint32_t)(now[i] != drawn_of[i]) << i;
	return moved;
}

void second_chips_update(void) {
	int x = 0, y = 0, w = 0, h = 0;
	bool up = second_chips_up(), tap = platform_second_tap(&x, &y, &w, &h);
	if (up && tap) {
		to_window(w, h, &x, &y);
		custom_touch_tap(x, y);
	}
	bool on = up && platform_second_finger(&x, &y, &w, &h);
	if (on) to_window(w, h, &x, &y);
	custom_touch_finger(on, x, y);
	/* (its cursor blinks and its picks fly at the GBA's pace, a frame of two
	 * shows them, and it slides in every one's; a window standing still is
	 * not drawn again. The 3DS never draws in two on end: platform_second.c) */
	GbaPiece p;
	uint32_t now[GBA_PIECE_BANDS];
	if ((custom_below_slides() || P.frame % 2 == 0) && window_piece(&p) && window_moved(&p, now)) platform_second_screen_soon();
}

uint32_t second_chips_keys(uint32_t keys) { return custom_touch_keys(keys); }

void second_chips_draw(int w, int h, bool stands, bool same) {
	Layout l = layout(w, h);
	const SDL_Rect b = l.head ? second_frame_rest_body(w, h) : (SDL_Rect){ 0, 0, w, h };
	if (!stands) {
		if (l.head) second_frame_run(w, h, "BATTLE", 0);
		fill_rect(b.x, b.y, b.w, b.h, PET_NAVY);
	} else if (!same) {
		/* (all that is not the window: the column, and the foes under it) */
		const int right = l.window.x + l.window.w, foot = l.window.y + l.window.h;
		fill_rect(right, b.y, b.x + b.w - right, foot - b.y, PET_NAVY);
		fill_rect(b.x, foot, b.w, b.y + b.h - foot, PET_NAVY);
	}
	if (!stands || !same) {
		int top = second_battle_foes(l.foes, l.across);
		if (l.foes.w == l.side.w) l.side.h = top - GAP - l.side.y;
		second_battle_side(l.side);
	}
	GbaPiece p;
	int stride;
	uint32_t *px = gfx_memory(&l.window, &stride), now[GBA_PIECE_BANDS];
	if (!px || !window_piece(&p)) return;
	uint32_t moved = window_moved(&p, now), pal[513];
	const SDL_Color c = PET_NAVY;
	/* (BN6's colours and the ground's, as all else drawn here takes them) */
	gba_piece_colours(&p, pal);
	pal[512] = (uint32_t)c.r << 24 | (uint32_t)c.g << 16 | (uint32_t)c.b << 8 | 255u;
	gfx_memory_colours(pal, 513);
	gba_piece_draw(&p, pal, stands ? moved : ~0u, pal[512], px, stride, l.scale);
	SDL_memcpy(drawn_of, now, sizeof drawn_of);
}
