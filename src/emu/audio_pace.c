/* The core's sound kept in step with the device: the rate's factor from the
 * ring's averaged fill, and what fills it after a hole (audio_pace.h). */
#include "audio_pace.h"

#include <string.h>

#define PACE_AVG  (1.0 / 40)   /* the average's weight a frame: about 0.67 s */
#define PACE_GAIN 0.02         /* the rate's change at a ring twice its target */
#define PACE_MAX  0.03         /* and at most */

#define FEW  48                /* a millisecond: not worth a join */
#define FEW_SLOW 240           /* ... nor this, where the game is slow and the next frame can have it */
#define LOOK 120               /* how far from what is asked for the best place is looked for */

double audio_pace(AudioPace *p, int fill, int target) {
	if (!p->primed) audio_pace_reset(p, fill);
	p->fill += (fill - p->fill) * PACE_AVG;
	double adj = 1.0 - PACE_GAIN * (p->fill - target) / target;
	if (adj < 1.0 - PACE_MAX) adj = 1.0 - PACE_MAX;
	if (adj > 1.0 + PACE_MAX) adj = 1.0 + PACE_MAX;
	return adj;
}

void audio_pace_reset(AudioPace *p, int fill) {
	p->fill = fill;
	p->primed = true;
}

int audio_pace_lacks(AudioPace *p, bool hole, int lost, int fill, int n, int target, int block) {
	int lacks = target + block / 2 - fill - n;
	p->lacks += lost;
	if (hole || p->lacks > lacks) p->lacks = lacks;
	if (p->lacks < FEW) p->lacks = 0;
	return p->lacks;
}

int audio_pace_owes(AudioPace *p, int n, int percent) {
	p->owed += n * (100 - percent) / percent;
	/* (the last of it, at the GBA's pace again) */
	if (percent == 100 && p->owed < FEW) p->owed = 0;
	return p->owed >= (percent < 100 ? FEW_SLOW : FEW) ? p->owed : 0;
}

void audio_pace_gave(AudioPace *p, int got) {
	int slow = p->lacks <= 0 || got < p->owed ? got : p->owed;
	p->owed -= slow;
	p->lacks -= got - slow;
}

/* How unlike the crossfade's `join` samples at `a` and at `b` are */
static int64_t unlike(const int16_t *a, const int16_t *b, int join) {
	int64_t sum = 0;
	for (int i = 0; i < join * 2; i += 8) {
		int64_t d = a[i] + a[i + 1] - b[i] - b[i + 1];
		sum += d * d;
	}
	return sum;
}

int audio_longer(int16_t *out, const int16_t *in, int n, int more, int join) {
	memcpy(out, in, (size_t)n * 4);
	const int at = n - join;   /* (where the crossfade begins, and the most there is to hear again) */
	if (more > at) more = at;
	int best = 0;
	int64_t least = 0;
	/* (from what is asked outwards: as good a place further off is not taken, in silence each is) */
	for (int off = 0; off <= LOOK; off += 2)
		for (int side = -1; side <= 1; side += 2) {
			int m = more + side * off;
			if (m < FEW || m > at) continue;
			int64_t u = unlike(in + at * 2, in + (at - m) * 2, join);
			if (!best || u < least) { best = m; least = u; }
		}
	if (!best) return n;
	for (int i = 0; i < join; ++i)
		for (int ch = 0; ch < 2; ++ch)
			out[(at + i) * 2 + ch] = (int16_t)((in[(at + i) * 2 + ch] * (join - i) + in[(at - best + i) * 2 + ch] * i) / join);
	memcpy(out + n * 2, in + (n - best) * 2, (size_t)best * 4);
	return n + best;
}
