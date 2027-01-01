/* title_hero.h */
#include "title_hero.h"

#include "bn6_faces.h"
#include "gfx.h"
#include "guardians.h"
#include "liberation_board.h"
#include "liberation_team.h"
#include "looks.h"
#include "looks_preview.h"
#include "rom.h"
#include "rom_hack.h"
#include "rom_hack_parts.h"
#include "sprite_frame.h"

#define FACE_W 40
#define FACE_H 48
#define STANCE 70   /* frames MegaMan stands between two shots */
#define SHOT 9      /* his buster's animation */

static struct {
	LooksPreview colours;
	Anim body;
	SDL_Rect stands;   /* his first picture's bounds, from his feet */
	int navi, stood;
} H;

static Sprite *of_bn5(int list, int index) {
	const XRom *x = &XR[XROM_BN5_DS_US];
	return x->data && x->layout && x->layout->sprite_lists ? sprite_get_rom(x->data, x->layout->sprite_lists, list, index) : NULL;
}

static Sprite *body_of(int navi) {
	const int cross = lib_mate_cross(navi);
	if (!navi) return sprite_get(SPR_BATTLE, 0);
	if (!cross) return of_bn5(SPR_NAVI, navi);
	const int hack = rom_hack_navi(cross) ? guardian_battle_sprite(cross) : -1;
	return hack > 0 ? sprite_get(SPR_BATTLE, hack) : sprite_get(SPR_NAVI, cross);
}

static Sprite *face_of(int navi) {
	const int own = lib_navi_sprite(navi);
	if (own) return of_bn5(SPR_MUGSHOT, own);
	const int face = navi ? guardian_face(lib_navi_guardian(navi)) : FACE_MEGAMAN;
	return face >= 0 ? sprite_get(SPR_MUGSHOT, face) : NULL;
}

void title_hero_open(void) {
	const Look look = looks_get(looks_slot());
	looks_preview_colours(&H.colours, &look);
}

void title_hero_stands(int navi) {
	Sprite *s = body_of(navi);
	H.navi = navi;
	H.stood = 0;
	H.body.spr = NULL;
	if (!s) return;
	anim_play(&H.body, s, 0);
	H.stands = sprite_ink(s, 0, 0);
}

void title_hero_step(void) {
	if (!H.body.spr) return;
	anim_update(&H.body);
	if (H.navi) return;
	if (++H.stood == STANCE) anim_play(&H.body, H.body.spr, SHOT);
	else if (H.stood > STANCE && H.body.done) title_hero_stands(0);
}

void title_hero_face(int navi, int x, int y, SDL_Rect in) {
	Sprite *s = face_of(navi);
	if (!s) return;
	gfx_clip(&in);
	if (!navi && H.colours.have[LOOKS_ART_FACE]) sprite_draw_palette(s, 0, 0, x + FACE_W / 2, y + FACE_H / 2, false, H.colours.pal[LOOKS_ART_FACE]);
	else sprite_draw_frame(s, 0, 0, x + FACE_W / 2, y + FACE_H / 2, false, 0, 0);
	gfx_clip(NULL);
}

void title_hero_body(SDL_Rect in, int up, int clear, int aside) {
	if (!H.body.spr) return;
	const int head = H.navi ? -H.stands.y : 0, least = 2;
	if (head > in.h - up) up = SDL_max(least, in.h - head);
	const int x = in.x + in.w / 2 - (head > in.h - up - clear ? aside : 0), y = in.y + in.h - up;
	gfx_clip(&in);
	if (!H.navi && H.colours.have[LOOKS_ART_BATTLE]) sprite_draw_palette(H.body.spr, H.body.anim, H.body.frame, x, y, false, H.colours.pal[LOOKS_ART_BATTLE]);
	else anim_draw(&H.body, x, y, false, 0, 0);
	gfx_clip(NULL);
}
