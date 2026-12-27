/* second_chips.h. The window stands on the left, where BN6 has it, at the
 * largest whole scale that leaves the PET's column its room: twice its size
 * on the AYN Thor's and the Retroid Pocket Duo's pictures, as it is on the
 * 3DS's. It says each chip's name, code and power itself, so the column has
 * what it does not: the chip's text, the picks by name, MegaMan's state,
 * the foes' HP (second_battle.c). The PET's header stands over them where
 * the window leaves it the height. */
#include "second_chips.h"

#include "custom_below.h"
#include "custom_touch.h"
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

/* (x, y) of the w x h picture in the window's own pixels */
static void to_window(int w, int h, int *x, int *y) {
	Layout l = layout(w, h);
	*x = *x < l.window.x ? -1 : (*x - l.window.x) / l.scale;
	*y = *y < l.window.y ? -1 : (*y - l.window.y) / l.scale;
}

/* The window's cursor blinks and its picks fly on the GBA's every frame: a
 * redraw of two (four on the 3DS, whose core draws for both screens) shows
 * them, each frame as it slides */
#ifdef __3DS__
#define PACE 4
#else
#define PACE 2
#endif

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
	if (up && (custom_below_slides() || P.frame % PACE == 0)) platform_second_screen_soon();
}

uint32_t second_chips_keys(uint32_t keys) { return custom_touch_keys(keys); }

void second_chips_draw(int w, int h, bool same) {
	Layout l = layout(w, h);
	if (!same) {
		SDL_Rect b = l.head ? second_frame_run(w, h, "BATTLE") : (SDL_Rect){ 0, 0, w, h };
		fill_rect(b.x, b.y, b.w, b.h, PET_NAVY);
		int top = second_battle_foes(l.foes, l.across);
		if (l.foes.w == l.side.w) l.side.h = top - GAP - l.side.y;
		second_battle_side(l.side);
	} else fill_rect(l.window.x, l.window.y, l.window.w, l.window.h, PET_NAVY);
	const uint32_t *px = custom_below_picture();
	if (px) gfx_core_picture(px, CUSTOM_BELOW_W, CUSTOM_BELOW_H, l.window.x, l.window.y, l.scale);
}
