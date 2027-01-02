/* crossmod.h: a mod's emotion window in BN6's.
 * BN6 draws one as a face of 32 pixels and a right end of 16 that is the
 * same for all, or a digit in its place, both in the face's palette: 1 the
 * frame, 2 what is behind the face and 15 a tone beside it. */
#include "crossmod.h"

#include <ctype.h>
#include <stdlib.h>
#include <string.h>

#include "bytes.h"

#define W      48   /* the tiles', */
#define H      16
#define FACE   32   /* ... the face's of them, */
#define WIDE   46   /* ... and as wide as BN6's window is */
#define SEAM   34   /* past the face a mod's is as wide as BN6's by this column, left out or again */

#define EYES   40   /* a portrait's are this far down it, in hundredths */
#define PLAIN   4   /* a window of no more colours has nobody in it: one the mod draws into as it plays */

static const uint8_t *at(const Crossmod *m, int x, int y) { return m->emotions + 4 * (y * m->emotions_w + x); }

/* how wide the window is in its picture, which may be wider */
static int drawn(const Crossmod *m) {
	for (int w = m->emotions_w; w; --w)
		for (int y = 0; y < H; ++y)
			if (at(m, w - 1, y)[3]) return w;
	return 0;
}

static bool plain(const Crossmod *m, int wide) {
	uint8_t had[PLAIN][4];
	int n = 0;
	for (int i = 0; i < H * wide; ++i) {
		const uint8_t *p = at(m, i % wide, i / wide);
		int k = 0;
		while (k < n && memcmp(had[k], p, 4)) ++k;
		if (k < n || !p[3]) continue;
		if (n == PLAIN) return false;
		memcpy(had[n++], p, 4);
	}
	return true;
}

/* the mod's window, `wide` of it, its right edge where BN6's is */
static void fitted(const Crossmod *m, int wide, uint8_t px[4 * W * H]) {
	memset(px, 0, 4 * W * H);
	for (int y = 0; y < H; ++y)
		for (int x = 0; x < WIDE; ++x) {
			int from = x - (WIDE - wide);
			if (x < SEAM) from = x;
			else if (from < SEAM) from = SEAM;
			if (from < wide) memcpy(px + 4 * (y * W + x), at(m, from, y), 4);
		}
	/* (the portrait's eyes in an empty one, inside its frame) */
	for (int i = 0; m->mug && plain(m, wide) && i < (H - 2) * (FACE - 1); ++i) {
		const int x = i % (FACE - 1), y = i / (FACE - 1), from = m->mug_w - FACE + 1 + x, down = m->mug_h * EYES / 100 + y;
		const uint8_t *p = from >= 0 && down < m->mug_h ? m->mug + 4 * (down * m->mug_w + from) : NULL;
		if (p && p[3]) memcpy(px + 4 * ((y + 1) * W + x + 1), p, 4);
	}
}

/* the colour most of the right end is but for `a` and `b`, 0 none */
static int behind(const uint8_t ink[W * H], int a, int b) {
	int n[16] = { 0 }, most = 0;
	for (int y = 1; y < H - 1; ++y)
		for (int x = SEAM; x < WIDE; ++x)
			if (ink[y * W + x] && ink[y * W + x] != a && ink[y * W + x] != b && ++n[ink[y * W + x]] > n[most]) most = ink[y * W + x];
	return most;
}

/* the tone beside 2: the right end's other, else the same again, or the nearest no darker (a digit in the frame's colour is read on it) */
static int beside(const uint8_t ink[W * H], uint16_t pal[16]) {
	int best = behind(ink, 1, 2), far = 1 << 20;
	if (best) return best;
	if (!memchr(ink, 15, W * H)) { pal[15] = pal[2]; return 15; }
	for (int i = 1; i < 16; ++i) {
		int d = 0, lighter = 0;
		for (int s = 0; s < 15; s += 5) {
			int by = (pal[i] >> s & 31) - (pal[2] >> s & 31);
			d += abs(by);
			lighter += by;
		}
		if (pal[i] && i != 2 && i != 1 && lighter >= 0 && d < far) { far = d; best = i; }
	}
	return best;
}

/* colours `a` and `b` in each other's places */
static void swap(uint8_t ink[W * H], uint16_t pal[16], int a, int b) {
	uint16_t c = pal[a];
	pal[a] = pal[b];
	pal[b] = c;
	for (int i = 0; i < W * H; ++i) ink[i] = (uint8_t)(ink[i] == a ? b : ink[i] == b ? a : ink[i]);
}

bool crossmod_face(const Crossmod *m, uint8_t tiles[CROSSMOD_FACE_BYTES], uint8_t pal[0x20]) {
	uint8_t px[4 * W * H], ink[W * H];
	uint16_t colours[16];
	const int wide = m->emotions && m->emotions_h >= H ? drawn(m) : 0;
	if (wide <= SEAM) return false;
	fitted(m, wide, px);
	crossmod_window(px, W, H, 0, 0, W, H, 15, ink, colours);
	if (ink[8]) swap(ink, colours, ink[8], 1);
	int c = behind(ink, 1, 0);
	if (c) swap(ink, colours, c, 2);
	/* (a number of the mod's own: BN6's says nothing of his, and would go over it) */
	for (int y = 1; m->emotions_count && c && y < H - 1; ++y)
		for (int x = SEAM; x < WIDE; ++x)
			if (ink[y * W + x] > 1) ink[y * W + x] = 2;
	c = c ? beside(ink, colours) : 0;
	if (c) swap(ink, colours, c, 15);
	memset(tiles, 0, CROSSMOD_FACE_BYTES);
	for (int y = 0; y < H; ++y)
		for (int x = 0; x < W; ++x) {
			int tile = x < FACE ? y / 8 * 4 + x / 8 : 8 + y / 8 * 2 + (x - FACE) / 8;
			tiles[tile * 32 + y % 8 * 4 + x % 8 / 2] |= (uint8_t)(ink[y * W + x] << (x & 1) * 4);
		}
	for (int i = 0; i < 16; ++i) put16(pal + 2 * i, colours[i]);
	return true;
}

bool crossmod_mood(const Crossmod *moods, const char *state, uint8_t tiles[CROSSMOD_FACE_BYTES], uint8_t pal[0x20]) {
	const CrossmodState *s = crossmod_state(moods, state);
	const size_t len = strlen(state);
	bool count = false;
	for (int i = 0; !s && i < moods->nstates; ++i)
		if (moods->states[i].n && !strncmp(moods->states[i].name, state, len) && isdigit((unsigned char)moods->states[i].name[len])) {
			s = &moods->states[i];
			count = true;
		}
	if (!s) return false;
	const CrossmodFrame *f = &moods->frames[s->first];
	uint8_t *px = f->w > 0 ? malloc(4 * (size_t)f->w * (size_t)f->h) : NULL;
	if (!px) return false;
	for (int y = 0; y < f->h; ++y) memcpy(px + 4 * (size_t)y * (size_t)f->w, moods->sheet + 4 * ((size_t)(f->y + y) * (size_t)moods->w + (size_t)f->x), 4 * (size_t)f->w);
	bool ok = crossmod_face(&(Crossmod){ .emotions = px, .emotions_w = f->w, .emotions_h = f->h, .emotions_count = count }, tiles, pal);
	free(px);
	return ok;
}
