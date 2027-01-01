/* title_navi.h. Drawn as the Liberation's team pick is (liberation_pick_draw.c),
 * with Navi Log's grid for its list, as there may be more of them than a
 * list shows, under two tabs: BN6's own and the mods'. A mod's pictures are its own pixels (crossmod_show.h) on one
 * picture of the window's size, made in the update and only shown by the
 * draw; MegaMan's are BN6's, in his colours (looks.h). */
#include "title_navi.h"

#include <SDL.h>
#include <ctype.h>
#include <stdlib.h>
#include <string.h>

#include "audio.h"
#include "bn6_faces.h"
#include "buttons.h"
#include "crossmod.h"
#include "controls_prompt.h"
#include "crossmod_show.h"
#include "custom_hero.h"
#include "game.h"
#include "gfx.h"
#include "lcd_canvas.h"
#include "looks.h"
#include "looks_preview.h"
#include "pet_look.h"
#include "pet_panel.h"
#include "platform.h"
#include "rom.h"
#include "title_built.h"
#include "title_moves.h"
#include "title_setup_text.h"

/* where it draws, from the picture's corner: the grid's window at the left
 * down to the rails; at the right the NAVIGATOR box's shape, his portrait
 * beside his charge, and under it STATUS's slot with his body */
#define WIN_X 7
#define WIN_Y 20
#define GRID_TOP (WIN_Y + LOOK_PILL_H + 2)   /* the grid's window, under the tabs' pills */
#define WIN_W 112
#define WIN_H (CORE_H - 6 - WIN_Y)
#define ACROSS 3
#define DOWN 3
#define CELL 29           /* a cell's portrait, its middle alone, */
#define STEP 31
#define CROP_X 5          /* ... from here in it */
#define CROP_Y 9
#define GRID_X (WIN_X + 8)
#define GRID_Y (GRID_TOP + 6)
#define SIDE_X (WIN_X + WIN_W + 3)
#define SIDE_W (CORE_W - SIDE_X - 7)
#define MUG_W 40
#define MUG_H 48
#define MUG_X (SIDE_X + 3)
#define MUG_Y (WIN_Y + 8)
#define SLOT_Y (WIN_Y + LOOK_NAV_H + 2)
#define SLOT_H (WIN_Y + WIN_H - SLOT_Y)
#define MOVES_X (CORE_W - 7 - TITLE_MOVES_W)   /* his moves' page: his portrait and his body in a column before the list */
#define COL_W (MOVES_X - 3 - WIN_X)
#define COL_MUG_X (WIN_X + (COL_W - MUG_W) / 2)
#define COL_SLOT_Y (WIN_Y + MUG_H + 7)
#define FEET_UP 9         /* his feet from the slot's foot, a shadow under them inside it */
#define TAG_H 22          /* MOVESET and BUILT-IN with their buttons in the slot's corner, */
#define MEGA_H 38         /* ... MegaMan over his feet under it (crossmod_reach's), */
#define ASIDE 24          /* ... and the way out from under it */
#define REST 10           /* frames the cursor rests on one before his battle pictures are read */
#define STANCE 70         /* frames he stands between two shots */

typedef struct { uint32_t px[MUG_W * MUG_H]; bool read, has; } Face;

static struct {
	bool shown, alone;       /* (the PET's: one Navi, no grid to go back to) */
	int page;                /* his moves or what he has built in in the grid's place, 0 the grid */
	int at, top, n, t, rest;
	int mod;                 /* the mod the cursor was last on, where the tab goes back to */
	Face *face;              /* each one's portrait, MegaMan's place empty */
	Crossmod *body;          /* who is under the cursor, once read */
	bool looked;             /* (or could not be) */
	const CrossmodState *state;
	int frame, held, stood;
	LooksPreview colours;
	Anim mega;
	uint32_t px[CORE_W * CORE_H];   /* the mods' pictures where they are shown */
	unsigned drawn;                 /* steps as it changes */
} S;

bool title_navi_shown(void) { return S.shown; }

static const char *name_of(int k) { return k ? custom_hero_name(k - 1) : setup_word(SW_MEGAMAN); }
/* (MegaMan alone on the first tab, the mods on the second: the cursor's tab, its first and how many) */
enum { TAB_BASE, TAB_MODS, TABS };
static int tab_of(int k) { return k ? TAB_MODS : TAB_BASE; }
static int first(void) { return S.at ? 1 : 0; }
static int many(void) { return S.at ? S.n - 1 : 1; }
static int rows(void) { return (many() + ACROSS - 1) / ACROSS; }
static SDL_Rect cell_of(int k) { k -= first(); return (SDL_Rect){ GRID_X + k % ACROSS * STEP, GRID_Y + (k / ACROSS - S.top) * STEP, CELL, CELL }; }
static bool in_sight(int k) { k -= first(); return k >= 0 && k < many() && k / ACROSS >= S.top && k / ACROSS < S.top + DOWN; }
static SDL_Rect tab_rect(int tab) { const int w = (WIN_W - LOOK_TAB_GAP) / TABS; return (SDL_Rect){ WIN_X + tab * (w + LOOK_TAB_GAP), WIN_Y, w, LOOK_PILL_H }; }

static SDL_Rect mug_of(void) { return S.page ? (SDL_Rect){ COL_MUG_X, WIN_Y + 2, MUG_W, MUG_H } : (SDL_Rect){ MUG_X, MUG_Y, MUG_W, MUG_H }; }
static SDL_Rect slot_of(void) {
	return S.page ? (SDL_Rect){ WIN_X, COL_SLOT_Y, COL_W, WIN_Y + WIN_H - COL_SLOT_Y } : (SDL_Rect){ SIDE_X, SLOT_Y, SIDE_W, SLOT_H };
}

/* ---- their pictures ---- */

static void copy(const Face *f, int fx, int fy, SDL_Rect to) {
	for (int y = 0; f->has && y < to.h; ++y) memcpy(S.px + (to.y + y) * CORE_W + to.x, f->px + (fy + y) * MUG_W + fx, 4 * (size_t)to.w);
}

/* the picture of them all again: the portraits in sight, the cursor's whole, his body */
static void compose(void) {
	const SDL_Rect slot = slot_of(), mug = mug_of();
	memset(S.px, 0, sizeof S.px);
	for (int k = 1; !S.page && k < S.n; ++k)
		if (in_sight(k)) copy(&S.face[k], CROP_X, CROP_Y, cell_of(k));
	if (S.at) copy(&S.face[S.at], 0, 0, mug);
	if (S.body && S.state) {
		const CrossmodShow in = { S.px + (slot.y + 1) * CORE_W + slot.x + 1, slot.w - 2, slot.h - 2, CORE_W };
		/* (a tall one stands beside the slot's tag) */
		const int aside = !S.page && crossmod_reach(S.body).head > SLOT_H - FEET_UP - TAG_H - MEGA_H ? ASIDE : 0;
		crossmod_show(S.body, &S.body->frames[S.state->first + S.frame], in.w / 2 - aside, in.h - FEET_UP, &in);
	}
	++S.drawn;
}

/* one's portrait read; of a mod with none the head of his battle body */
static void face_read(int k) {
	Face *f = &S.face[k];
	const CrossmodShow out = { f->px, MUG_W, MUG_H, MUG_W };
	Crossmod *m = crossmod_part(custom_hero_file(k - 1), CROSSMOD_TALK);
	f->read = true;
	f->has = m && crossmod_show_face(m, &out);
	crossmod_free(m);
	if (f->has || !(m = crossmod_read(custom_hero_file(k - 1)))) return;
	const CrossmodFrame *stands = &m->frames[crossmod_state(m, "IDLE")->first];
	crossmod_show(m, stands, MUG_W / 2, stands->oy + CROP_Y, &out);
	f->has = true;
	crossmod_free(m);
}

/* the next of the portraits in sight, the cursor's first: whether there was one */
static bool faces_step(void) {
	int k = S.at;
	if (!k || S.face[k].read)
		for (k = S.top * ACROSS + 1; k < S.n && in_sight(k) && S.face[k].read; ++k) { }
	if (!in_sight(k) || !k) return false;
	face_read(k);
	return true;
}

/* ---- his body ---- */

static void body_drop(void) {
	crossmod_free(S.body);
	S.body = NULL;
	S.state = NULL;
	S.looked = false;
	S.rest = S.frame = S.held = S.stood = 0;
}

static void mega_stands(void) {
	Sprite *s = sprite_get(SPR_BATTLE, 0);
	if (s) anim_play(&S.mega, s, 0);
}

/* his stance, a shot after a while, and the stance again: whether his picture is another */
static bool body_step(void) {
	if (!S.at) {
		if (!S.mega.spr) return false;
		anim_update(&S.mega);
		if (++S.stood == STANCE) anim_play(&S.mega, S.mega.spr, 9);   /* (the buster's) */
		else if (S.stood > STANCE && S.mega.done) { mega_stands(); S.stood = 0; }
		return false;
	}
	if (!S.looked && ++S.rest >= REST) {
		S.looked = true;
		S.body = crossmod_read(custom_hero_file(S.at - 1));
		if (S.body) S.state = crossmod_state(S.body, "IDLE");
		return S.body != NULL;
	}
	if (!S.state) return false;
	const CrossmodState *idle = crossmod_state(S.body, "IDLE"), *shoot = crossmod_state(S.body, "SHOOT");
	++S.stood;
	if (++S.held < S.body->frames[S.state->first + S.frame].time) return false;
	S.held = 0;
	if (S.state != idle && S.frame + 1 == S.state->n) { S.state = idle; S.frame = S.stood = 0; }
	else if (S.state == idle && shoot && S.stood >= STANCE) { S.state = shoot; S.frame = 0; }
	else S.frame = (S.frame + 1) % S.state->n;
	return true;
}

/* ---- its keys ---- */

static void scroll(void) {
	int row = (S.at - first()) / ACROSS;
	if (row < S.top) S.top = row;
	if (row >= S.top + DOWN) S.top = row - DOWN + 1;
}

static void to(int k) {
	if (k == S.at) return;
	if (tab_of(k) != tab_of(S.at)) S.top = 0;
	S.at = k;
	if (k) S.mod = k;
	body_drop();
	mega_stands();
	scroll();
	compose();
	audio_sfx(SFX_CURSOR);
}

/* down `d` rows of the tab, a short last row's end for what is past it, and round */
static void by_rows(int d) {
	int was = S.at - first(), row = (was / ACROSS + d + rows()) % rows(), k = row * ACROSS + was % ACROSS;
	to(first() + (k < many() ? k : many() - 1));
}

/* the tab `tab`, where its cursor was */
static void to_tab(int tab) { if (tab != tab_of(S.at)) to(tab == TAB_MODS ? S.mod : 0); }

/* his page `page`, and back from it */
static void turn(int page) {
	S.page = S.page == page ? 0 : page;
	compose();
	audio_sfx(SFX_CURSOR);
}

/* a tap on a portrait takes the cursor there, on the cursor's chooses him; on his body it turns the page */
static bool tapped(void) {
	int x, y;
	if (!platform_tap(&x, &y)) return false;
	SDL_Point p = { x - P.core_x, y - P.core_y };
	const SDL_Rect slot = slot_of();
	if (SDL_PointInRect(&p, &slot)) turn(S.page ? S.page : NAVI_MOVES);
	for (int tab = 0; !S.page && tab < TABS; ++tab) {
		const SDL_Rect r = tab_rect(tab);
		if (SDL_PointInRect(&p, &r)) { to_tab(tab); return false; }
	}
	for (int k = first() + S.top * ACROSS; !S.page && in_sight(k); ++k) {
		SDL_Rect r = cell_of(k);
		if (!SDL_PointInRect(&p, &r)) continue;
		if (k == S.at) return true;
		to(k);
		break;
	}
	return false;
}

void title_navi_open(int chosen) {
	title_navi_close();
	S.n = custom_hero_count() + 1;
	S.face = calloc((size_t)S.n, sizeof *S.face);
	if (!S.face) return;
	S.shown = true;
	S.page = 0;
	S.alone = false;
	S.at = chosen >= 0 && chosen < S.n ? chosen : 0;
	S.mod = S.at ? S.at : 1;
	S.t = 0;
	S.top = 0;
	scroll();
	const Look look = looks_get(looks_slot());
	looks_preview_colours(&S.colours, &look);
	mega_stands();
	compose();
	platform_picture_taps(true);
}

void title_navi_close(void) {
	if (!S.shown) return;
	S.shown = false;
	body_drop();
	free(S.face);
	S.face = NULL;
	platform_picture_taps(false);
}

/* (a file a frame: the cursor is never held up) */
static void pictures_step(void) {
	const bool face = faces_step();
	if ((!face && body_step()) || face) compose();
}

void title_navi_open_page(int who, int page) {
	title_navi_open(who);
	S.alone = S.shown;
	S.page = page;
	compose();
}

/* (L and R turn to the other page, the button that opened it or B closes it) */
static bool alone_done(void) {
	const int to = btn_pressed(BTN_L) ? NAVI_MOVES : btn_pressed(BTN_R) ? NAVI_BUILT : 0;
	int x, y;
	if (btn_pressed(BTN_A | BTN_B | BTN_START) || (to && to == S.page) || platform_tap(&x, &y)) return true;
	if (to) turn(to);
	pictures_step();
	return false;
}

int title_navi_update(void) {
	++S.t;
	/* (its first frame's keys are the ones that opened it) */
	if (S.alone) return S.t > 1 && alone_done() ? NAVI_BACK : NAVI_CHOOSING;
	bool tap = tapped();
	if (tap || btn_pressed(BTN_A | BTN_START)) { audio_sfx(SFX_SELECT); return S.at; }
	if (S.page && btn_pressed(BTN_B)) { turn(S.page); return NAVI_CHOOSING; }
	if (btn_pressed(BTN_B)) { audio_sfx(SFX_CANCEL); return NAVI_BACK; }
	/* (left and right go on through both tabs) */
	if (btn_pressed(BTN_SELECT) && !S.page) to_tab(S.at ? TAB_BASE : TAB_MODS);
	else if (btn_repeat(BTN_LEFT)) to((S.at + S.n - 1) % S.n);
	else if (btn_repeat(BTN_RIGHT)) to((S.at + 1) % S.n);
	/* (no grid on his moves' page: up and down the one before and after) */
	else if (btn_repeat(BTN_UP)) S.page ? to((S.at + S.n - 1) % S.n) : by_rows(-1);
	else if (btn_repeat(BTN_DOWN)) S.page ? to((S.at + 1) % S.n) : by_rows(1);
	else if (btn_pressed(BTN_L | BTN_R)) turn(btn_pressed(BTN_L) ? NAVI_MOVES : NAVI_BUILT);
	pictures_step();
	return NAVI_CHOOSING;
}

/* what the one under the cursor has built in, NULL nothing or not yet read */
static const CrossmodTraits *built(void) { return S.at && S.looked ? custom_hero_traits(S.at - 1) : NULL; }

void title_navi_describe(FILE *f) {
	if (!S.shown) return;
	fprintf(f, "naviselect %s\nnavitab %s\nnaviplace %d/%d\n", name_of(S.at), S.at ? "mods" : "base", S.at - first() + 1, many());
	if (S.page != NAVI_MOVES) fprintf(f, "navimoves none\n");
	else if (!S.at || S.body) title_moves_describe(f, S.body);
	if (S.page == NAVI_BUILT) title_built_describe(f, built());
}

/* ---- drawn ---- */

static void pictures_draw(int x0, int y0) {
	static SDL_Texture *tex;
	static unsigned drawn, colours;
	static int lost;
	static uint32_t px[CORE_W * CORE_H];
	if (tex && lost != P.textures_lost) tex = NULL;
	if (!tex || drawn != S.drawn || colours != lcd_canvas_gen()) {
		if (!tex) tex = SDL_CreateTexture(P.renderer, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_STREAMING, CORE_W, CORE_H);
		if (!tex) return;
		SDL_SetTextureBlendMode(tex, SDL_BLENDMODE_BLEND);
		memcpy(px, S.px, sizeof px);
		lcd_canvas_pixels(px, CORE_W * CORE_H);
		SDL_UpdateTexture(tex, NULL, px, CORE_W * 4);
		drawn = S.drawn;
		colours = lcd_canvas_gen();
		lost = P.textures_lost;
	}
	SDL_Rect at = { x0, y0, CORE_W, CORE_H };
	SDL_RenderCopy(P.renderer, tex, NULL, &at);
}

/* MegaMan's portrait, its corner at (x, y), kept in `in` */
static void mega_face(int x, int y, SDL_Rect in) {
	Sprite *s = sprite_get(SPR_MUGSHOT, FACE_MEGAMAN);
	if (!s) return;
	gfx_clip(&in);
	if (S.colours.have[LOOKS_ART_FACE]) sprite_draw_palette(s, 0, 0, x + MUG_W / 2, y + MUG_H / 2, false, S.colours.pal[LOOKS_ART_FACE]);
	else sprite_draw_frame(s, 0, 0, x + MUG_W / 2, y + MUG_H / 2, false, 0, 0);
	gfx_clip(NULL);
}

static void mega_body(SDL_Rect in) {
	if (!S.mega.spr) return;
	const int x = in.x + in.w / 2, y = in.y + in.h - FEET_UP;
	if (S.colours.have[LOOKS_ART_BATTLE]) sprite_draw_palette(S.mega.spr, S.mega.anim, S.mega.frame, x, y, false, S.colours.pal[LOOKS_ART_BATTLE]);
	else anim_draw(&S.mega, x, y, false, 0, 0);
}

static void grid_draw(int x0, int y0) {
	SDL_Rect win = { x0 + WIN_X, y0 + GRID_TOP, WIN_W, WIN_Y + WIN_H - GRID_TOP };
	look_window(win.x, win.y, win.w, win.h, 0, true);
	for (int tab = 0; tab < TABS; ++tab) {
		const SDL_Rect r = tab_rect(tab);
		const char *name = setup_word(tab == TAB_MODS ? SW_TAB_MODS : SW_TAB_BASE);
		const bool lit = tab == tab_of(S.at);
		if (lit) look_button(x0 + r.x, y0 + r.y, r.w - 1, r.h - 1);
		else look_pill(x0 + r.x, y0 + r.y, r.w);
		look_title(x0 + r.x + (r.w - look_title_width(name)) / 2, y0 + r.y + 4, name, lit ? LOOK_PAGE : LOOK_TEXT);
	}
	control_tag(win.x + win.w - 11, win.y + win.h - 13, BTN_SELECT, setup_word(S.at ? SW_TAB_BASE : SW_TAB_MODS));
	for (int k = first() + S.top * ACROSS; in_sight(k); ++k) {
		SDL_Rect r = cell_of(k);
		r.x += x0;
		r.y += y0;
		fill_rect(r.x, r.y, r.w, r.h, LOOK_SLOT);
		if (!k) mega_face(r.x - CROP_X, r.y - CROP_Y, r);
	}
	look_scroll(win, 0, S.top, DOWN, rows());
}

static void name_caps(char *out, size_t n) {
	snprintf(out, n, "%s", name_of(S.at));
	for (char *c = out; *c; ++c) *c = (char)toupper((unsigned char)*c);
}

/* the NAVIGATOR box's shape: his name its label, his portrait, and on the page what he charges */
static void side_draw(int x0, int y0) {
	char label[24];
	name_caps(label, sizeof label);
	look_info(x0 + SIDE_X, y0 + WIN_Y, SIDE_W, LOOK_NAV_H, label);
	SDL_Rect mug = { x0 + MUG_X, y0 + MUG_Y, MUG_W, MUG_H }, page = { mug.x + MUG_W, mug.y, SIDE_W - MUG_W - 5, MUG_H };
	fill_rect(mug.x, mug.y, mug.w, mug.h, LOOK_SLOT);
	if (!S.at) mega_face(mug.x, mug.y, mug);
	fill_rect(page.x, page.y, page.w, page.h, LOOK_PAGE);
	const char *strong = S.at ? S.looked ? custom_hero_strong(S.at - 1) : "" : setup_word(SW_BUSTER);
	char both[48];
	if (S.at && S.looked && custom_hero_held(S.at - 1)[0]) {
		/* (two lines hold its first word and theirs) */
		snprintf(both, sizeof both, "%.*s %s", (int)strcspn(strong, " "), strong, setup_word(SW_AND_CHIPS));
		strong = both;
	}
	if (strong[0]) {
		look_text(page.x + 4, page.y + 2, setup_word(SW_CHARGED), LOOK_DIM, LOOK_INK_SHADE, TEXT_LEFT);
		look_wrapped(strong, page.x + 4, page.y + 2 + LOOK_NAV_LINE, page.w - 6, 2, LOOK_INK, LOOK_INK_SHADE);
	}
	SDL_Rect slot = look_slot(x0 + SIDE_X, y0 + SLOT_Y, SIDE_W, SLOT_H);
	if (!S.at) mega_body(slot);
}

/* his pages: his portrait and his body down the left, the list beside them */
static void moves_draw(int x0, int y0) {
	const SDL_Rect mug = mug_of(), slot = slot_of(), face = { x0 + mug.x, y0 + mug.y, mug.w, mug.h };
	look_box(face.x - 2, face.y - 2, face.w + 4, face.h + 4, LOOK_SLOT);
	if (!S.at) mega_face(face.x, face.y, face);
	SDL_Rect in = look_slot(x0 + slot.x, y0 + slot.y, slot.w, slot.h);
	if (!S.at) mega_body(in);
	if (S.page == NAVI_BUILT && (!S.at || S.looked)) title_built_draw(x0 + MOVES_X, y0 + WIN_Y, built(), S.alone);
	else if (!S.at || S.body) title_moves_draw(x0 + MOVES_X, y0 + WIN_Y, S.body);
	else look_window(x0 + MOVES_X, y0 + WIN_Y, TITLE_MOVES_W, TITLE_MOVES_H, 0, false);
}

void title_navi_draw(int x0, int y0) {
	char note[24];
	pet_panel_draw(x0, y0, setup_word(S.page == NAVI_BUILT ? SW_BUILT : S.page ? SW_MOVES : SW_NAVIS));
	if (S.page) name_caps(note, sizeof note);
	else snprintf(note, sizeof note, "%d/%d", S.at - first() + 1, many());
	look_band_note(x0, y0, CORE_W, note, LOOK_PAGE);
	if (S.page) moves_draw(x0, y0);
	else {
		grid_draw(x0, y0);
		side_draw(x0, y0);
	}
	pictures_draw(x0, y0);
	if (!S.page) {
		SDL_Rect c = cell_of(S.at);
		look_corners(x0 + c.x - 2, y0 + c.y - 2, c.w + 4, c.h + 4);
		control_tag(x0 + SIDE_X + SIDE_W - 3, y0 + SLOT_Y + 3, BTN_L, setup_word(SW_MOVES));
		control_tag(x0 + SIDE_X + SIDE_W - 3, y0 + SLOT_Y + 14, BTN_R, setup_word(SW_BUILT));
	}
	look_fade_in(x0, y0, CORE_W, CORE_H, S.t);
}
