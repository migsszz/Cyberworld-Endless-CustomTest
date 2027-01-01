/* navi_body.h */
#include "navi_body.h"

#include <stdlib.h>
#include <string.h>

#include "bn5.h"
#include "bn5_ds.h"
#include "bn6.h"
#include "bn6_forms.h"
#include "bytes.h"
#include "navi_powers5.h"
#include "rom.h"
#include "rom_ds.h"
#include "xnavi.h"

#define BUS        0x08000000u
#define SHARED     16      /* the animations every one of them has at MegaMan's numbers */
#define ANIMS      24      /* MegaMan's */
#define OWN_ANIMS  NAVI_POWERS5_ANIMS   /* ... and where his own past the sixteen are for the attacks that are his */
#define FRAMES_MOST 1024
#define FRAME      20      /* a frame: its tiles, palette, sub-animation and objects, then its time and its end's flag (+18) */
#define ENDS       0x80
#define HOLDS      64      /* numbers past the sprite's: one frame of animation n alone */

/* What MegaMan does past the sixteen: a shot, a landing, an arm raised, its swing, a charge; then three BN6 leaves him out of, his
 * Cross's own drawn in his place: the Navi stands */
static const uint8_t megaman[ANIMS - SHARED] = { 0xE, 7, HOLDS + 0xC, 0xC, 0, 0, 0, 0 };

/* ---- his sprite ---- */

/* A sprite of `has` animations at `s`, its header's four bytes first, `n` bytes that may be read: his table grown to MegaMan's 24
 * and his frames after it, each of whose four places counts `by` further on. NULL where it is no such sprite */
static uint8_t *frames_of(const uint8_t *s, uint32_t n, uint32_t by, const uint8_t past[ANIMS - SHARED], size_t extra, size_t *size) {
	const uint32_t has = n > 8 ? get32(s + 4) / 4 : 0, count = OWN_ANIMS + ANIMS - SHARED;
	if (has < SHARED || has > OWN_ANIMS || n < 4 + 4 * has) return NULL;
	uint8_t *d = calloc(1, 4 + 4 * count + (size_t)FRAMES_MOST * FRAME + extra);
	if (!d) return NULL;
	uint8_t *b = d + 4;
	uint32_t next = 4 * count;
	memcpy(d, s, 4);
	d[3] = (uint8_t)count;
	for (uint32_t a = 0; a < has; ++a) {
		uint32_t f = get32(s + 4 + 4 * a), same = 0;
		while (same < a && get32(s + 4 + 4 * same) != f) ++same;
		put32(b + 4 * a, same < a ? get32(b + 4 * same) : next);
		for (bool end = same < a; !end; f += FRAME, next += FRAME) {
			/* (room left for the one frame of each of his own past the sixteen) */
			if (f > n - 4 || n - 4 - f < FRAME || next >= 4 * count + (FRAMES_MOST - (ANIMS - SHARED)) * FRAME) { free(d); return NULL; }
			memcpy(b + next, s + 4 + f, FRAME);
			for (uint32_t w = 0; w < 4; ++w) put32(b + next + 4 * w, get32(b + next + 4 * w) + by);
			end = b[next + 18] & ENDS;
		}
	}
	uint32_t own[ANIMS];
	for (uint32_t a = 0; a < ANIMS; ++a) own[a] = a < has ? get32(b + 4 * a) : 0;
	for (uint32_t a = has; a < count; ++a) put32(b + 4 * a, own[0]);
	for (uint32_t a = SHARED; a < ANIMS; ++a) {
		put32(b + 4 * (OWN_ANIMS + a - SHARED), own[a < has ? a : 0]);
		uint32_t to = past[a - SHARED] ? past[a - SHARED] : megaman[a - SHARED];
		if (to < ANIMS) { put32(b + 4 * a, own[to < has ? to : 0]); continue; }
		memcpy(b + next, b + own[to - HOLDS], FRAME);
		b[next + 18] |= ENDS;
		put32(b + 4 * a, next);
		next += FRAME;
	}
	*size = 4 + next;
	return d;
}

/* BN5's, his pictures after his frames: `s` all of his own bytes */
static bool copied(const uint8_t *s, uint32_t n, const uint8_t past[ANIMS - SHARED], CrossmodSprite *out) {
	size_t frames;
	out->data = frames_of(s, n, 0, past, 0, &frames);
	free(out->data);
	out->data = out->data ? frames_of(s, n, (uint32_t)frames - 4, past, n, &out->size) : NULL;
	if (!out->data) return false;
	memcpy(out->data + out->size, s + 4, n - 4);
	out->size += n - 4;
	return true;
}

/* BN6's, his pictures where the cartridge has them (a hack's own can be larger than the room for one): the frames' places count
 * back to them, round the 32 bits BN6 adds them in */
static bool pointed(uint32_t sprite, uint32_t at, const uint8_t past[ANIMS - SHARED], CrossmodSprite *out) {
	if (!rom_is_ptr(sprite)) return false;   /* (compressed: not as he is) */
	out->data = frames_of(R.data + (sprite - BUS), ROM_SIZE - (sprite - BUS), sprite - at, past, 0, &out->size);
	return out->data;
}

/* ---- his emotion window ---- */

/* window `i` of his: his face's tiles, its right end's, its palette */
static void window(CrossmodBody *out, int i, const uint8_t *face, const uint8_t *end, const uint8_t *pal) {
	_Static_assert(sizeof out->face[0] == BN6_LINK_FACE + BN6_LINK_FACE_END, "a window is a face and its right end");
	memcpy(out->face[i], face, BN6_LINK_FACE);
	memcpy(out->face[i] + BN6_LINK_FACE, end, BN6_LINK_FACE_END);
	memcpy(out->face_pal[i], pal, sizeof out->face_pal[i]);
}

/* BN5's Navi `n`'s (1 ProtoMan to 12 ToadMan): as he is, worried, and in Full Synchro */
static int windows5(int n, CrossmodBody *out) {
	const uint8_t *d = rom_ds_navi_faces();
	if (!d || n < 1 || n > BN5_DS_NAVIS) return 0;
	const uint8_t *pals = d + 2 * BN5_DS_NAVIS * BN5_DS_NAVI_FACE;
	const int shown[3][2] = { { n - 1, 2 * (n - 1) }, { BN5_DS_NAVIS + n - 1, 2 * BN5_DS_NAVIS + n - 1 }, { n - 1, 2 * (n - 1) + 1 } };
	for (int i = 0; i < 3; ++i) {
		const uint8_t *face = d + (size_t)shown[i][0] * BN5_DS_NAVI_FACE;
		window(out, i, face, face + BN6_LINK_FACE, pals + 0x20 * shown[i][1]);
	}
	return 3;
}

/* BN6's Navi `n`'s (1 HeatMan to 5 ChargeMan), which he has where Lan sends him out in MegaMan's place: no worried one */
static int windows6(int n, CrossmodBody *out) {
	if (n < 1 || n > BN6_LINK_NAVIS) return 0;
	const uint8_t *face = R.data + (BN6_LINK_FACES - BUS) + (size_t)(n - 1) * BN6_LINK_FACE, *pals = R.data + (BN6_LINK_FACE_PALS - BUS) + 0x40 * (n - 1);
	const uint8_t *end = R.data + (BN6_LINK_FACE_ENDS - BUS);
	window(out, 0, face, end, pals);
	window(out, 1, face, end, pals);
	window(out, 2, face, end, pals + 0x20);
	return 3;
}

/* ---- */

bool navi_body_read(bool bn5, const NaviLook *look, CrossmodBody *out) { return navi_body_read_to(bn5, look, crossmod_body_at(), out); }

bool navi_body_read_to(bool bn5, const NaviLook *look, uint32_t at, CrossmodBody *out) {
	memset(out, 0, sizeof *out);
	const uint8_t *rom = bn5 ? XR[XROM_BN5_DS_US].data : R.data;
	if (!rom || !R.data) return false;
	uint32_t lists = bn5 ? XR[XROM_BN5_DS_US].layout->sprite_lists : R.layout->sprite_lists, n = 0;
	uint8_t *s = bn5 ? xnavi_sprite_bytes(rom, lists, BN6_SPRITES_NAVIS, look->sprite, &n) : NULL;
	bool ok = bn5 ? s && copied(s, n, look->past, &out->sprite) : pointed(get32(R.data + (get32(R.data + lists + 4 * BN6_SPRITES_NAVIS) - BUS) + 4 * (uint32_t)look->sprite), at, look->past, &out->sprite);
	free(s);
	if (!ok) return false;
	out->sprite.slash = -1;
	/* (BN5 keeps 30 points a Navi, BN6 four more: MegaMan's) */
	uint32_t points = bn5 ? BN5_ARM_RECORD : BN6_ARM_RECORD, table = get32(rom + ((bn5 ? BN5_ARM_LISTS + 8 : BN6_ARM_NAVIS_REF) - BUS)) - BUS;
	memcpy(out->arms, R.data + (BN6_MEGAMAN_ARMS - BUS), sizeof out->arms);
	if (table + points * (uint32_t)(look->sprite + 1) <= ROM_SIZE) memcpy(out->arms, rom + table + points * (uint32_t)look->sprite, points);
	out->faces = bn5 ? windows5(look->navi, out) : windows6(look->navi, out);
	return true;
}

void navi_body_free(CrossmodBody *b) {
	free(b->sprite.data);
	memset(b, 0, sizeof *b);
}
