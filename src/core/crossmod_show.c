/* crossmod_show.h. A picture is the sheet's own pixels, so it is as the mod
 * draws it: what the game shows in its place has BN6's fifteen inks. */
#include "crossmod_show.h"

#include <string.h>

/* picture `f` with its point on (at_x, at_y) of `out` */
static void put(const Crossmod *m, const CrossmodFrame *f, int at_x, int at_y, bool flip, const CrossmodShow *out) {
	for (int y = 0; y < f->h; ++y)
		for (int x = 0; x < f->w; ++x) {
			const uint8_t *p = m->sheet + 4 * ((size_t)(f->y + y) * (size_t)m->w + (size_t)(f->x + x));
			int tx = at_x + (flip ? f->ox - x : x - f->ox), ty = at_y + y - f->oy;
			if (p[3] < 128 || tx < 0 || ty < 0 || tx >= out->w || ty >= out->h) continue;
			out->px[ty * out->stride + tx] = 0xFF000000u | (uint32_t)p[0] << 16 | (uint32_t)p[1] << 8 | p[2];
		}
}

void crossmod_show(const Crossmod *m, const CrossmodFrame *f, int x, int y, const CrossmodShow *out) {
	const CrossmodFrame *cape = crossmod_worn(m, f), *arm = crossmod_arm(m, f);
	put(m, f, x, y, f->flip, out);
	if (cape) put(m, cape, x, y, f->flip != cape->flip, out);
	if (arm) put(m, arm, x + (f->flip ? f->ox - f->bx : f->bx - f->ox), y + f->by - f->oy, f->flip != arm->flip, out);
}

bool crossmod_show_face(const Crossmod *talk, const CrossmodShow *out) {
	const CrossmodState *s = crossmod_state(talk, "IDLE");
	if (!s) s = &talk->states[0];
	if (!s->n) return false;
	/* (its middle on theirs, wherever the mod puts its point) */
	CrossmodFrame f = talk->frames[s->first];
	f.ox = (int16_t)(f.w / 2);
	f.oy = (int16_t)(f.h / 2);
	f.flip = false;
	put(talk, &f, out->w / 2, out->h / 2, false, out);
	return f.w > 0;
}
