/* BN6's chip window (its Custom screen's) on the second screen, where
 * Options' Chip select says so (docs/design/second-screen.md, The chip
 * window below): the window's pixels go to the second screen's panel as
 * BN6 draws them, and the game's screen keeps the whole field, as SELECT
 * shows it, with the foes' names. The battle runs as it always does: the
 * picture alone is laid out for two screens. */
#ifndef CW_CUSTOM_BELOW_H
#define CW_CUSTOM_BELOW_H

#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

/* The window, as wide and as high as BN6 draws it */
#define CUSTOM_BELOW_W 120
#define CUSTOM_BELOW_H 160

/* After each frame of the core (EMU_STEP_PICTURE): its picture without
 * the window, where one is up in a battle of the run's */
void custom_below_frame(void);
/* Whether the last frame's window is below; its picture then, drawn when
 * first asked for: rows of 240 pixels as emu_video's, the window in the
 * first 120 (what it does not cover EMU_REDRAW_BARE) */
bool custom_below_up(void);
const uint32_t *custom_below_picture(void);
/* ... whether it is sliding in or out, another picture every frame */
bool custom_below_slides(void);
/* Which screen the window is on and the element under its cursor, for a
 * headless run's state (docs/devtools/scenarios.md); none off the Custom screen */
void custom_below_describe(FILE *f);

#endif
