/* BN6's chip window (its Custom screen's) on the second screen, where
 * Options' Chip select says so (docs/engine/second-screen.md, The chip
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
/* How the core's next frame runs: EMU_FRAME_COVERED while the Custom
 * screen is up and the window goes below, whose frames' pictures
 * custom_below_frame makes, else 0 */
unsigned custom_below_how(void);
/* Whether the last frame's window is below, whether it is sliding in or
 * out there, another picture every frame, and whether it is about to slide
 * in, none of it to be seen yet */
bool custom_below_up(void);
bool custom_below_slides(void);
bool custom_below_coming(void);
/* The window as the frame's video memory has it, for whoever draws it: BG3
 * at the frame's own registers, its map (BN6_WINDOW_MAP_COLS a row) with
 * the window alone on it, and OAM with the sprites on it alone; the tiles
 * and the colours are the frame's. Its picture is the top left
 * CUSTOM_BELOW_W x CUSTOM_BELOW_H of the GBA's screen. False with none
 * below. Good until the core's next frame is done. */
typedef struct { const uint8_t *vram, *pal, *map, *oam, *io; } CustomWindow;
bool custom_below_window(CustomWindow *out);
/* For a headless run's state (docs/devtools/scenarios.md): whether the core
 * drew the last frame's picture; on the Custom screen, which screen the
 * window is on and the element under its cursor */
void custom_below_describe(FILE *f);

#endif
