/* options_colours.h. Drawing changes nothing. */
#include "options_colours.h"

#include "bn6_map.h"
#include "pet_look.h"

#define ACROSS 3
#define BLOCK  12   /* a block's face */
#define CRYSTAL_H 20

void options_colours_draw(SDL_Rect f) {
	const int step = f.w / ACROSS, left = f.x + (f.w - step * ACROSS) / 2;
	for (int i = 0; i < 6; ++i) look_block(i + 1, left + i % ACROSS * step + (step - BLOCK - 1) / 2, f.y + 2 + i / ACROSS * (BLOCK + 3), BLOCK);
	/* (the crystal in the first three of its palettes: blue, green and purple; at a frame whose sparks fly
	 * clear of it, and kept off the blocks) */
	const SDL_Rect row = { f.x, f.y + f.h - CRYSTAL_H, f.w, CRYSTAL_H };
	gfx_clip(&row);
	for (int i = 0; i < ACROSS; ++i)
		sprite_draw_frame(sprite_get(SPR_OBJECT, BN6_MD_SPRITE), 0, 4, left + i * step + step / 2, f.y + f.h - 1, false, SPRITE_PAL_PAST + i, FX_NO_SHADOW);
	gfx_clip(NULL);
}
