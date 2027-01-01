/* navi_field.h. A sprite (gfx.h's) is a header of four bytes, the last the
 * number of animations, then the offset of each one's pictures, each 20
 * bytes with four offsets of its own, all counted from past the header: a
 * longer list of animations moves every one of them. */
#include "navi_field.h"

#include <stdlib.h>
#include <string.h>

#include "bytes.h"

#define HEAD 4u
#define PICTURE 20u
#define LAST 0x80   /* a picture's +18: its animation's last */
enum { AIM = 51, AIMS = 4, FIGHT = 41, DOWN = 4 };   /* (crossmod_field.c's numbers) */

static int stands_in(int a, int has) {
	if (a < has && a < NAVI_FIELD_SAME) return a;
	const int b = a >= AIM && a < AIM + AIMS ? FIGHT + a - AIM : a < FIGHT ? a % 8 : DOWN;
	return b < has ? b : 0;
}

bool navi_field(const uint8_t *s, size_t n, int anims, size_t most, CrossmodSprite *out) {
	if (!s || n < HEAD + 4) return false;
	const int has = (int)(get32(s + HEAD) / 4);
	const uint32_t body = (uint32_t)(n - HEAD);
	if (has <= DOWN || has > 255 || anims <= 0 || anims > 255 || 4u * (uint32_t)has > body) return false;
	const int longer = anims > has ? 4 * (anims - has) : 0, list = anims > has ? anims : has;
	if (n + (size_t)longer > most) return false;
	uint8_t *d = malloc(n + (size_t)longer), *moved = calloc(body / PICTURE + 1, 1);
	if (!d || !moved) { free(d); free(moved); return false; }
	memcpy(d, s, HEAD);
	d[3] = (uint8_t)list;
	memcpy(d + HEAD + 4 * (size_t)list, s + HEAD + 4 * (size_t)has, body - 4 * (size_t)has);
	bool ok = true;
	for (int a = 0; ok && a < has; ++a) {
		uint32_t f = get32(s + HEAD + 4 * a);
		for (ok = f >= 4u * (uint32_t)has; ok; f += PICTURE) {
			if (!(ok = f + PICTURE <= body)) break;
			/* (pictures two animations share are moved once: they stand in one row, 20 bytes each) */
			const uint32_t k = (f - 4u * (uint32_t)has) / PICTURE;
			for (int w = 0; !moved[k] && w < 4; ++w) put32(d + HEAD + longer + f + 4 * w, get32(s + HEAD + f + 4 * w) + (uint32_t)longer);
			moved[k] = 1;
			if (s[HEAD + f + 18] & LAST) break;
		}
	}
	for (int a = 0; a < list; ++a) put32(d + HEAD + 4 * a, get32(s + HEAD + 4 * (a < anims ? stands_in(a, has) : a)) + (uint32_t)longer);
	free(moved);
	if (!ok) { free(d); return false; }
	*out = (CrossmodSprite){ d, n + (size_t)longer, -1, 0 };
	return true;
}
