/* custom_cross.h */
#include "custom_cross.h"

#include <ctype.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "cross_rows.h"
#include "cross_choice.h"
#include "crossmod_chips.h"
#include "crossmod.h"
#include "crossmod_install.h"
#include "crossmod_strike.h"
#include "crossselect.h"
#include "emu.h"
#include "game.h"
#include "platform.h"
#include "powers.h"
#include "rom.h"

#define BUS     0x08000000u
#define SHIELD_UP 20         /* his shield flies as high as he holds it, in pixels */
#define BOSS_FLIES 36       /* frames an encounter's star or moon is in the air between two panels at most, its pictures over again till then */
#define PLAIN_WINDOW 4   /* an emotion window of no more colours has nobody in it */
#define EYES    40           /* where a portrait's eyes are down it, in hundredths: the row's face starts there (and at its right, the way he looks) */

static bool tried;                    /* (the core has started: what was on then, and what of it plays) */
static char asked[CROSS_CHOICES][256];
static bool plays[CROSS_CHOICES];

bool custom_cross_here(void) { return CROSSMOD_ROOM != 0; }

static int asked_at(const char *file) {
	for (int k = 0; k < CROSS_CHOICES; ++k)
		if (file[0] && !strcmp(file, asked[k])) return k;
	return -1;
}

bool custom_cross_waits(const char *file) { return tried && cross_choice_at(file) != asked_at(file); }
bool custom_cross_failed(const char *file) { return tried && asked_at(file) >= 0 && !plays[asked_at(file)] && cross_choice_at(file) >= 0; }

/* the ROMs' folder */
static const char *rom_folder(void) {
	static char dir[1024];
	const char *set = launcher_rom_dir();
	if (set && set[0]) return set;
	snprintf(dir, sizeof dir, "%s", R.path);
	char *end = strrchr(dir, '/');
	if (end) *end = 0;
	else snprintf(dir, sizeof dir, ".");
	return dir;
}

bool custom_cross_each(bool (*take)(const char *path, void *user), void *user) {
	return crossmod_each(cross_choice()->dir, take, user) || crossmod_each(rom_folder(), take, user);
}

bool custom_cross_foes(bool (*take)(const char *path, void *user), void *user) {
	return crossmod_foe_each(cross_choice()->dir, take, user) || crossmod_foe_each(rom_folder(), take, user);
}

/* one that is on, read; NULL where it is not there or none */
static Crossmod *read_in(const char *file) {
	char path[1400];
	return file[0] && (crossmod_find(cross_choice()->dir, file, path, sizeof path) || crossmod_find(rom_folder(), file, path, sizeof path)) ? crossmod_read(path) : NULL;
}

/* what sets it apart, in the words of the others' */
const char *custom_cross_strong(const Crossmod *m) {
	if (crossmod_strike(m->charged)) return crossmod_strike(m->charged)->name;
	if (m->charged == CROSSMOD_SHOOTING) return "Shooting Buster";
	if (m->charged == CROSSMOD_ROLLING) return "Hell's Rolling";
	if (m->charged == CROSSMOD_BUBBLER) return "Bubbler";
	if (m->charged == CROSSMOD_WAVE) return "Poison wave";
	if (m->chips == CROSSMOD_HELD_CHIPS) return "Charges chips";
	if (m->chips == CROSSMOD_HELD_ELEMENT) return crossmod_hold_name(&m->holds);
	return m->kind == CROSSMOD_SWORD ? "Sword chips +50" : "Buster attack +1";
}

/* what the game says of the k-th: NULL none */
static void said(int k, const Crossmod *m) {
	static char names[CROSS_CHOICES][CROSSMOD_NAME + 6];
	if (m) snprintf(names[k], sizeof names[k], "%sCross", m->name);
	powers_cross_custom(k, m ? names[k] : NULL, "Breaker", m ? custom_cross_strong(m) : "");
}

void custom_cross_ready(void) {
	static char known[CROSS_CHOICES][256];
	for (int k = 0; !tried && custom_cross_here() && k < CROSS_CHOICES; ++k) {
		const char *file = cross_choice()->file[k];
		if (!strcmp(file, known[k])) continue;
		snprintf(known[k], sizeof known[k], "%s", file);
		Crossmod *m = read_in(file);
		said(k, m);
		crossmod_free(m);
	}
}

/* his face out of his emotion window, inside its frame: false where the mod has none, or an empty one it draws into as it plays */
#define WINDOW_H 16
static bool row_window(const Crossmod *m, uint8_t px[CROSS_FACE_H * CROSS_FACE_W], uint16_t colours[16]) {
	int shown = 0;
	if (!m->emotions || m->emotions_w <= CROSS_FACE_W || m->emotions_h < WINDOW_H) return false;
	crossmod_window(m->emotions, m->emotions_w, m->emotions_h, 0, 1, CROSS_FACE_W, WINDOW_H - 2, 15, px, colours);
	/* (the row's last lines are under the window's frame) */
	for (int y = WINDOW_H - 2; y < CROSS_FACE_H; ++y) memcpy(px + y * CROSS_FACE_W, px + (WINDOW_H - 3) * CROSS_FACE_W, CROSS_FACE_W);
	for (int i = 1; i < 16; ++i) shown += memchr(px, i, CROSS_FACE_H * CROSS_FACE_W) != NULL;
	return shown > PLAIN_WINDOW;
}

/* the row's: his face in the emotion window, else his portrait round the eyes, else his head as he stands */
static bool row_make(const Crossmod *m, uint8_t *art, uint8_t *pals) {
	uint8_t px[CROSS_FACE_H * CROSS_FACE_W];
	uint16_t colours[16];
	char called[CROSSMOD_ROW_NAME + 1] = "";
	for (int i = 0, n = 0; m->name[i] && n < CROSSMOD_ROW_NAME; ++i)
		if (isalnum((unsigned char)m->name[i])) { called[n++] = (char)toupper((unsigned char)m->name[i]); called[n] = 0; }
	if (row_window(m, px, colours)) return cross_row_custom(px, colours, called, art, pals);
	if (m->mug) crossmod_window(m->mug, m->mug_w, m->mug_h, m->mug_w - CROSS_FACE_W, m->mug_h * EYES / 100, CROSS_FACE_W, CROSS_FACE_H, 15, px, colours);
	else {
		const CrossmodFrame *f = &m->frames[crossmod_state(m, "IDLE")->first];
		crossmod_window(m->sheet, m->w, m->h, f->x + f->ox - CROSS_FACE_W / 2, f->y, CROSS_FACE_W, CROSS_FACE_H, 15, px, colours);
	}
	return cross_row_custom(px, colours, called, art, pals);
}

/* (whether he shoots with an arm of his own, drawn in the picture or put over it) */
static bool armed(const Crossmod *m) {
	const CrossmodState *s = crossmod_state(m, "SHOOT");
	return s && (!m->frames[s->first].armed || crossmod_arm(m, &m->frames[s->first]));
}

uint32_t custom_cross_base(uint32_t word) {
	uint32_t at = word - BUS < ROM_SIZE ? rom_u32(word - BUS) - BUS : ROM_SIZE;
	return at < ROM_SIZE ? at : 0;
}

CrossmodPut custom_cross_put(const Crossmod *m, const CrossmodSprite *sprite) {
	return (CrossmodPut){ .kind = m->kind, .charged = m->charged, .rate = m->rate, .chips = m->chips, .armed = armed(m), .reach = crossmod_reach(m), .sprite = sprite, .moves = m->boss, .nmoves = m->nboss, .holds = m->holds, .special = m->special };
}

/* what each of an encounter's moves, or a character's others, sends, one sprite for those that send the same */
static void boss_effects(const Crossmod *m, CrossEffects *of, CrossmodPut *put) {
	for (int i = m->nboss ? 0 : CROSSMOD_ON_CHIP; i < (m->nboss ? m->nboss : CROSSMOD_ONS); ++i) {
		const CrossmodStrike *s = crossmod_strike((CrossmodCharged)m->boss[i]);
		if (!s) continue;
		const char *const flown[] = { NULL, s->flies };
		for (int k = m->nboss ? 0 : i; s->flies && k < i && !put->boss[i]; ++k) {
			const char *had = crossmod_strike((CrossmodCharged)m->boss[k])->flies;
			if (had && !strcmp(had, s->flies)) put->boss[i] = put->boss[k];
		}
		if (s->flies && !put->boss[i] && crossmod_effect(m, flown, 2, s->up, s->act == STRIKE_ROOTS ? s->each : BOSS_FLIES, CROSSMOD_EFFECTS, &of->boss[i])) put->boss[i] = &of->boss[i];
	}
}

void custom_cross_effects(const Crossmod *m, CrossEffects *of, CrossmodPut *put) {
	/* (BN6's wave plays its second animation; its glow none, then charging, then full) */
	static const char *const thrown[] = { NULL, "BOOMERANG" }, *const sparks[] = { NULL, "CHARGING", "CHARGED" };
	memset(of, 0, sizeof *of);
	boss_effects(m, of, put);
	if (m->nboss) return;
	if (crossmod_shields(m) && crossmod_effect(m, thrown, 2, SHIELD_UP, 0, CROSSMOD_EFFECTS, &of->thrown)) put->thrown = &of->thrown;
	if (m->charge && crossmod_effect(m->charge, sparks, 3, 0, 0, CROSSMOD_EFFECTS, &of->sparks)) put->sparks = &of->sparks;
	const CrossmodStrike *strike = crossmod_strike(m->charged);
	const char *const flown[] = { NULL, strike && strike->flies ? strike->flies : strike ? strike->stays : NULL, strike ? strike->stays : NULL };
	if (flown[1] && crossmod_effect(m, flown, flown[2] ? 3 : 2, strike->up, strike->act == STRIKE_JET ? strike->each : strike->act == STRIKE_FLIES ? STRIKE_FRIEND : 0, CROSSMOD_EFFECTS, &of->flown)) put->flown = &of->flown;
}

void custom_cross_effects_free(CrossEffects *of) {
	free(of->sparks.data);
	free(of->thrown.data);
	free(of->flown.data);
	for (int i = 0; i < CROSSMOD_BOSS; ++i) free(of->boss[i].data);
	memset(of, 0, sizeof *of);
}

static bool put(int k, const Crossmod *m) {
	static uint8_t arts[CROSS_CHOICES][2 * CROSSSELECT_ROW_BYTES], all_pals[CROSS_CHOICES][2 * 0x20];
	uint8_t *art = arts[k], *pals = all_pals[k];
	uint8_t face[CROSSMOD_FACE_BYTES], face_pal[0x20];
	CrossmodSprite sprite;
	/* (MegaMan's own, the first of his list: a hack's where its Sprites play) */
	uint32_t base = custom_cross_base(rom_u32(R.layout->sprite_lists));
	if (!base || !crossmod_sprite(m, R.data + base, ROM_SIZE - base, crossmod_room(), &sprite)) {
		fprintf(stderr, "custom cross: %s could not be drawn as BN6 draws MegaMan\n", m->name);
		return false;
	}
	bool faced = crossmod_face(m, face, face_pal), rowed = row_make(m, art, pals);
	CrossmodPut p = custom_cross_put(m, &sprite);
	CrossEffects effects;
	custom_cross_effects(m, &effects, &p);
	p.face = faced ? face : NULL;
	p.face_pal = face_pal;
	p.row = rowed ? art : NULL;
	p.row_pal = pals;
	bool ok = crossmod_install(k, &p);
	printf("custom cross: %s %s (%d bytes, %d tiles)\n", m->name, ok ? "put in" : "NOT put in", (int)sprite.size, sprite.tiles);
	free(sprite.data);
	custom_cross_effects_free(&effects);
	return ok;
}

void custom_cross_install(void) {
	/* (once, as the core lives through every run of a sitting) */
	if (!custom_cross_here() || tried) return;
	tried = true;
	for (int k = 0; k < CROSS_CHOICES; ++k) {
		snprintf(asked[k], sizeof asked[k], "%s", cross_choice()->file[k]);
		Crossmod *m = read_in(asked[k]);
		if (asked[k][0] && !m) fprintf(stderr, "custom cross: %s is not there, or cannot be read\n", asked[k]);
		plays[k] = m && put(k, m);
		said(k, plays[k] ? m : NULL);
		crossmod_free(m);
	}
}
