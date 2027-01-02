/* custom_mate.h */
#include "custom_mate.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "crossmod.h"
#include "crossmod_strike.h"
#include "crossmod_install.h"
#include "crossmod_show.h"
#include "cross_choice.h"
#include "custom_hero.h"
#include "debug.h"
#include "lcd_canvas.h"
#include "liberation_board.h"
#include "platform.h"
#include "xnavi.h"

#define MUG_W 40
#define MUG_H 48
#define MATES CHARACTER_CHOICES   /* as many as the setup lists: the pull shows any of them */
#define NORMAL_NAVI 0x3E          /* who stands for an encounter, made for a battle alone: BN6's Normal Navi, his sprite and his portrait (docs/rom/graphics.md) */
#define BODY_MOST 0x11000u        /* a teammate's place less his portrait (xnavi.c, MATE_ROOM) */

typedef struct {
	uint32_t id;
	bool there, encounter, moves_known, face_known, made;
	char path[1400], name[CROSSMOD_NAME + 1];
	CrossmodCharged charged;
	CrossmodSprite body, mug;      /* BN6's format, made the first time a board has him */
	uint32_t *px;                  /* his portrait, as the mod draws it */
	SDL_Texture *tex;
	unsigned colours;
	int lost;
} Mate;
static Mate *mates;
static int nmates;

void custom_mate_forget(void) {
	for (int i = 0; i < nmates; ++i) {
		free(mates[i].body.data);
		free(mates[i].mug.data);
		free(mates[i].px);
		if (mates[i].tex && mates[i].lost == P.textures_lost) SDL_DestroyTexture(mates[i].tex);
	}
	nmates = 0;
}

static Mate *mate(uint32_t id) {
	for (int i = 0; i < nmates; ++i)
		if (mates[i].id == id) return &mates[i];
	if (!id || (!mates && !(mates = calloc(MATES, sizeof *mates)))) return NULL;
	if (nmates == MATES) custom_mate_forget();
	Mate *m = &mates[nmates++];
	memset(m, 0, sizeof *m);
	m->id = id;
	m->there = custom_hero_path(id, m->path, sizeof m->path);
	m->encounter = m->there && crossmod_foe_there(m->path);
	if (m->there) (m->encounter ? crossmod_foe_name : crossmod_name_of)(m->path, m->name, sizeof m->name);
	return m;
}

bool custom_mate_there(uint32_t id) {
	const Mate *m = mate(id);
	return m && m->there;
}

const char *custom_mate_name(uint32_t id) {
	const Mate *m = mate(id);
	return m ? m->name : "";
}

static Mate *moves(uint32_t id) {
	Mate *m = mate(id);
	if (!m || m->moves_known) return m;
	m->moves_known = true;
	Crossmod *c = m->there ? crossmod_read(m->path) : NULL;
	if (c) m->charged = c->charged;
	crossmod_free(c);
	return m;
}

const char *custom_mate_moves(uint32_t id) {
	static const char *const words[] = { [CROSSMOD_SHOT] = "Buster", [CROSSMOD_SLASH] = "Sword", [CROSSMOD_SHOOTING] = "ShootBuster",
		[CROSSMOD_ROLLING] = "HellsRolling", [CROSSMOD_BUBBLER] = "Bubbler", [CROSSMOD_WAVE] = "Poison wave" };
	const Mate *m = moves(id);
	if (m && crossmod_strike(m->charged)) return crossmod_strike(m->charged)->name;
	return words[m ? m->charged : CROSSMOD_SHOT];
}

int custom_mate_command(uint32_t id) {
	/* (his attack's reach on the board: a sword's sweep across, a spray's
	 * burst at its end, the wheels' three abreast, a wave over all before
	 * it, a bubble round the team; a plain buster MegaMan's own) */
	static const uint8_t by[] = { [CROSSMOD_SHOT] = LIB_DO_LONGSWRD, [CROSSMOD_SLASH] = LIB_DO_WIDESWRD, [CROSSMOD_SHOOTING] = LIB_DO_NAPALM,
		[CROSSMOD_ROLLING] = LIB_DO_SCRENDIV, [CROSSMOD_BUBBLER] = LIB_DO_MAGNET, [CROSSMOD_WAVE] = LIB_DO_TOMAHAWK };
	/* (a mod's own by how it strikes: what flies or runs down the row a long reach, what breaks a guard the drill's) */
	static const uint8_t own[] = { [STRIKE_FLIES] = LIB_DO_TOMAHAWK, [STRIKE_SEEKS] = LIB_DO_SEARCH, [STRIKE_COLUMN] = LIB_DO_WIDESWRD,
		[STRIKE_REACHES] = LIB_DO_LONGSWRD, [STRIKE_FLAMES] = LIB_DO_NAPALM, [STRIKE_JET] = LIB_DO_NAPALM, [STRIKE_STEPS] = LIB_DO_SCRENDIV, [STRIKE_RIDES] = LIB_DO_LONGSWRD };
	const Mate *m = moves(id);
	if (m && crossmod_strike(m->charged)) return own[crossmod_strike(m->charged)->act];
	return by[m ? m->charged : CROSSMOD_SHOT];
}

int custom_mate_body(int k, uint32_t id) {
	Mate *m = mate(id);
	if (!m || !m->there) return -1;
	if (m->encounter) return NORMAL_NAVI;
	if (!m->made) {
		m->made = true;
		if (!custom_hero_field(m->path, BODY_MOST, &m->body) || !custom_hero_mug(m->path, &m->mug))
			fprintf(stderr, "character: %s has no walk or portrait for the board\n", m->name);
	}
	int s = xnavi_mate_own(k, (const uint8_t *const[2]){ m->body.data, m->mug.data }, (size_t[2]){ m->body.size, m->mug.size });
	if (emu_debug_on()) fprintf(stderr, "character: %s in teammate's place %d: %#x, %d and %d bytes\n", m->name, k, s, (int)m->body.size, (int)m->mug.size);
	return s;
}

/* his portrait read; of a mod with none the head of his battle body */
static void face_read(Mate *m) {
	m->face_known = true;
	if (!m->there || !(m->px = calloc(MUG_W * MUG_H, sizeof *m->px))) return;
	const CrossmodShow out = { m->px, MUG_W, MUG_H, MUG_W };
	Crossmod *c = crossmod_part(m->path, CROSSMOD_TALK);
	bool has = c && crossmod_show_face(c, &out);
	crossmod_free(c);
	if (has || !(c = crossmod_read(m->path))) return;
	const CrossmodFrame *stands = &c->frames[crossmod_state(c, "IDLE")->first];
	crossmod_show(c, stands, MUG_W / 2, stands->oy + 8, &out);
	crossmod_free(c);
}

void custom_mate_face(uint32_t id, int x, int y) {
	Mate *m = mate(id);
	if (!m) return;
	if (!m->face_known) face_read(m);
	if (!m->px) return;
	if (m->tex && m->lost != P.textures_lost) m->tex = NULL;
	if (!m->tex || m->colours != lcd_canvas_gen()) {
		static uint32_t px[MUG_W * MUG_H];
		if (!m->tex) m->tex = SDL_CreateTexture(P.renderer, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_STATIC, MUG_W, MUG_H);
		if (!m->tex) return;
		SDL_SetTextureBlendMode(m->tex, SDL_BLENDMODE_BLEND);
		memcpy(px, m->px, sizeof px);
		lcd_canvas_pixels(px, MUG_W * MUG_H);
		SDL_UpdateTexture(m->tex, NULL, px, MUG_W * 4);
		m->colours = lcd_canvas_gen();
		m->lost = P.textures_lost;
	}
	SDL_Rect at = { x, y, MUG_W, MUG_H };
	SDL_RenderCopy(P.renderer, m->tex, NULL, &at);
}
