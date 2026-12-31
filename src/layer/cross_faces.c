/* cross_faces.h. Gregar draws Falzar's Crosses in battle, MegaMan's body
 * in the Cross's palette under the Cross's overlay (the helmet and the
 * armour, BN6_FORM_OVERLAYS), and has no face of theirs for the emotion
 * window. A face here is the head of that picture at its own size, 29 x 14
 * pixels in Gregar's own frame: a line above and below and one at the
 * left, on a ground of the Navi's title card's colour. Its colours are
 * Gregar's faces' too, as the count under the face is drawn in them: 1 the
 * frame, 2 the ground, 15 white. Numbers only in the code: the pixels are
 * the player's ROM's. */
#include "cross_faces.h"

#include <limits.h>
#include <string.h>

#include "bn6.h"
#include "bn6_navis.h"
#include "crossfaces.h"
#include "guardians.h"
#include "portrait.h"
#include "rom.h"

#define BUS     0x08000000u
#define FACE_W  32
#define FACE_H  16
#define IN_X    3        /* the picture in the frame, */
#define IN_Y    1
#define IN_W    29
#define IN_H    14
#define HEAD_X  (-7)     /* ... whose top left is this from MegaMan's feet (chosen by eye: every one of the five shows his eyes) */
#define HEAD_Y  (-39)
#define C_FRAME 1
#define C_GROUND 2
#define C_FIRST 3
#define C_WHITE 15
#define WHITE   0x7FFFu
#define SOME    (2 * 16)  /* the body's sixteen colours and the overlay's */

/* the overlays' kinds, Falzar's five in the forms' order (the literals of
 * BN6_FORM_OVERLAYS' routines, their low bytes) */
static const uint8_t overlay[CROSSFACES] = { 0x05, 0x0E, 0x09, 0x0D, 0x12 };

static long gap(uint16_t a, uint16_t b) {
	long d = 0;
	for (int s = 0; s < 15; s += 5) {
		long c = (long)(a >> s & 31) - (long)(b >> s & 31);
		d += c * c;
	}
	return d;
}

static uint16_t rgb(int r, int g, int b) { return (uint16_t)(r | g << 5 | b << 10); }

/* the head: each pixel a colour of `pal` (the body's, then the overlay's), -1 none */
static bool head(int k, int16_t px[IN_H][IN_W], uint16_t pal[SOME]) {
	static uint8_t body[IN_H][IN_W], over[IN_H][IN_W];
	const uint8_t *sprites = R.data + (rom_u32(BN6_OVERLAY_SPRITES_REF - BUS) - BUS) + 2 * overlay[k];
	int colours = R.data[BN6_FORM_PALETTES - BUS + 6 + (uint32_t)k];
	if (!portrait_sprite(BN6_SPRITES_MEGAMAN, 0, colours, HEAD_X, HEAD_Y, IN_W, IN_H, &body[0][0], pal) ||
		!portrait_sprite(sprites[0] / 4, sprites[1], 0, HEAD_X, HEAD_Y, IN_W, IN_H, &over[0][0], pal + 16)) return false;
	for (int y = 0; y < IN_H; ++y)
		for (int x = 0; x < IN_W; ++x) px[y][x] = (int16_t)(over[y][x] ? 16 + over[y][x] : body[y][x] ? body[y][x] : -1);
	return true;
}

/* the colours of `pal` in use cut to the twelve a face has beside its frame, ground and white: the two nearest made one,
 * the more used of them, until they fit; `as` each one's number in the face, `out` the face's colours */
static void reduce(int16_t px[IN_H][IN_W], const uint16_t pal[SOME], uint8_t as[SOME], uint16_t out[16]) {
	int count[SOME] = { 0 }, to[SOME], left = 0;
	for (int y = 0; y < IN_H; ++y)
		for (int x = 0; x < IN_W; ++x)
			if (px[y][x] >= 0) ++count[px[y][x]];
	for (int i = 0; i < SOME; ++i) { to[i] = i; left += count[i] > 0; }
	while (left > C_WHITE - C_FIRST) {
		long least = LONG_MAX;
		int a = 0, b = 0;
		for (int i = 0; i < SOME; ++i)
			for (int j = 0; j < SOME; ++j)
				if (i != j && count[i] && count[j] >= count[i] && gap(pal[i], pal[j]) < least) { least = gap(pal[i], pal[j]); a = i; b = j; }
		count[b] += count[a];
		count[a] = 0;
		for (int i = 0; i < SOME; ++i) if (to[i] == a) to[i] = b;
		--left;
	}
	int n = C_FIRST;
	for (int i = 0; i < SOME; ++i)
		if (count[i]) { out[n] = pal[i]; as[i] = (uint8_t)n++; }
	for (int i = 0; i < SOME; ++i) as[i] = as[to[i]];
	for (; n < C_WHITE; ++n) out[n] = out[C_FIRST];
}

/* a colour in a mood: his own, worried (Gregar's are duller), in Beast Out (its channels turned, as Gregar's orange is green there) */
static uint16_t in_mood(uint16_t c, int mood) {
	int r = c & 31, g = c >> 5 & 31, b = c >> 10 & 31;
	if (mood == 1) return rgb((r * 3 + 8) / 4, g * 3 / 4, (b * 3 + 4) / 4);
	return mood ? rgb(b, r, (g + b + 1) / 2) : c;
}

bool cross_faces_make(uint8_t *tiles, uint8_t *pals) {
	if (!R.data) return false;
	memset(tiles, 0, CROSSFACES * CROSSFACE_BYTES);
	for (int k = 0; k < CROSSFACES; ++k) {
		int16_t px[IN_H][IN_W];
		uint16_t pal[SOME], out[16] = { 0 };
		uint8_t as[SOME] = { 0 };
		if (!head(k, px, pal)) return false;
		reduce(px, pal, as, out);
		const Guardian *g = guardian(6 + k);
		out[C_FRAME] = rgb(g->r >> 5, g->g >> 5, g->b >> 5);
		out[C_GROUND] = rgb(31 - (31 - (g->r >> 3)) / 2, 31 - (31 - (g->g >> 3)) / 2, 31 - (31 - (g->b >> 3)) / 2);
		out[C_WHITE] = WHITE;
		for (int y = 0; y < FACE_H; ++y)
			for (int x = 2; x < FACE_W; ++x) {
				int ix = x - IN_X, iy = y - IN_Y;
				int c = ix < 0 || iy < 0 || iy >= IN_H ? C_FRAME : px[iy][ix] < 0 ? C_GROUND : as[px[iy][ix]];
				tiles[k * CROSSFACE_BYTES + (y / 8 * 4 + x / 8) * 32 + y % 8 * 4 + x % 8 / 2] |= (uint8_t)(x & 1 ? c << 4 : c);
			}
		for (int mood = 0; mood < CROSSFACE_MOODS; ++mood)
			for (int i = 1; i < 16; ++i) {
				uint16_t c = i == C_WHITE ? out[i] : in_mood(out[i], mood);
				uint8_t *p = pals + (mood * CROSSFACES + k) * 0x20 + 2 * i;
				p[0] = (uint8_t)c;
				p[1] = (uint8_t)(c >> 8);
			}
	}
	return true;
}

void cross_faces_install(void) {
	static uint8_t tiles[CROSSFACES * CROSSFACE_BYTES], pals[CROSSFACES * CROSSFACE_MOODS * 0x20];
	/* (his body in the cartridge's look, not a hack's in the same place) */
	rom_as_cartridge(true);
	bool made = cross_faces_make(tiles, pals);
	rom_as_cartridge(false);
	if (made) crossfaces_install(tiles, pals);
}
