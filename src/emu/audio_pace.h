/* The core's sound kept in step with the device (emu_sound.c's ring): the
 * GBA makes 59.73 frames of sound a second and the loop runs 60, so the
 * rate the core's sound is resampled to is nudged by how full the ring is.
 * After a hole the ring is filled again with the sound itself. */
#ifndef AUDIO_PACE_H
#define AUDIO_PACE_H

#include <stdbool.h>
#include <stdint.h>

/* Allow one more 60 Hz frame (800 stereo samples) for a late 3DS update. */
#define AUDIO_TARGET_3DS (1536 + 800)

typedef struct {
	double fill;   /* the ring's fill, averaged over about two thirds of a second */
	int lacks;     /* what it lacks after a hole and is still to be given (audio_pace_lacks) */
	int owed;      /* what a game slower than the GBA is behind the device (audio_pace_owes) */
	bool primed;
} AudioPace;

/* The ring's fill after a frame's sound in: the factor on the core's output
 * rate (1 the device's own). From the average, not the fill itself, as the
 * device reads in blocks of up to a few frames: the fill seen after each
 * frame swings by a block, and the pitch followed it frame to frame (10 to
 * 40 cents, a warble on every held note). */
double audio_pace(AudioPace *p, int fill, int target);
/* The ring cut to `fill`, too full: the average starts there again. */
void audio_pace_reset(AudioPace *p, int fill);

/* A frame's `n` samples on their way into the ring, which holds `fill`: how
 * much longer they should be (audio_longer). None but after a hitch that
 * took `lost` samples, or a `hole`, a read since the last frame that found
 * the ring dry. The loop lets the time go (frame_pace.h), so the ring would
 * stay as low until the nudge has filled it, a second or two, and every
 * frame a little late meanwhile be another hole. Filled to half a read
 * (`block`) over its target at most, as the device's next read may come at
 * once. */
int audio_pace_lacks(AudioPace *p, bool hole, int lost, int fill, int n, int target, int block);
/* The same where the game runs at `percent` of the GBA's pace (50 to 100),
 * a fight at the player's own: how much longer a frame's `n` samples should
 * be to last as long as it stands. A few samples wait for the next frame,
 * as one long join is heard less than several short ones. */
int audio_pace_owes(AudioPace *p, int n, int percent);
/* ... and how much more the ring is to hold there, for the updates without
 * a frame: one of 60 Hz and half of one, so that a stall is heard less
 * often than at the GBA's pace and not more */
#define AUDIO_ROOM_SLOW 1200
/* A frame made longer by `got`, for either of the two */
void audio_pace_gave(AudioPace *p, int got);
/* `n` stereo samples into `out` (room for twice as many), longer by about
 * `more`, or as much as they have room for (all but `join`): their end
 * heard twice, joined by a crossfade of `join` samples where it is most
 * like what came before. How many they are. */
#define AUDIO_JOIN 240        /* 5 ms at 48 kHz */
#define AUDIO_JOIN_SLOW 160   /* ... where every frame is made longer, up to twice as long nearly */
int audio_longer(int16_t *out, const int16_t *in, int n, int more, int join);

#endif
