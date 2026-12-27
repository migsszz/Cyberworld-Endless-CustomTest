/* The second screen's part of the platform (platform_second.c), for
 * platform.c's frame log. */
#ifndef CW_PLATFORM_SECOND_H
#define CW_PLATFORM_SECOND_H

#include <stdint.h>

#include "platform.h"

/* The largest picture drawn for a second screen: twice the 3DS's bottom
 * screen each way */
#define SECOND_MAX_W 640
#define SECOND_MAX_H 480
/* The least a picture leaves the panels' roomy layout (the chip window
 * twice its size with what it holds beside it: second_chips.c), where the
 * 3DS's 320 x 240 has the close one */
#define ROOMY_W 360
#define ROOMY_H 320

/* The picture's size for a display of dw x dh pixels, shown at a whole
 * scale: the largest that leaves room for the panels' roomy layout (the
 * AYN Thor's 1240 x 1080 drawn at 413 x 360, the Retroid Pocket Duo's
 * 1280 x 960 at 426 x 320), or on a small one the 3DS's */
static inline void platform_second_fit(int dw, int dh, int *w, int *h) {
	int k = 1, small = 1;
	while (dw / (k + 1) >= ROOMY_W && dh / (k + 1) >= ROOMY_H) ++k;
	while (dw / (small + 1) >= SECOND_W && dh / (small + 1) >= SECOND_H) ++small;
	/* (a display with a roomy picture at its own pixels alone, a 640 x 480
	 * one: too fine to read, so the 3DS's at twice its size) */
	if (k == 1) k = small;
	*w = SDL_min(dw / k, SECOND_MAX_W);
	*h = SDL_min(dh / k, SECOND_MAX_H);
	if (*w < SECOND_W || *h < SECOND_H) { *w = SECOND_W; *h = SECOND_H; }
}

/* The second screen's draws since the last call, their time in the
 * performance counter's ticks into `ticks` */
int platform_second_parts(uint64_t *ticks);
/* Once a frame in platform_poll: the finger on the second screen (the
 * 3DS's bottom one, read from its touch panel; Android's display's, handed
 * over by Java) kept for platform_second_finger, one let go for
 * platform_second_tap */
void platform_second_poll(void);

#endif
