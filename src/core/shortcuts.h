/* The Shortcuts screen (docs/game/shortcuts.md): what the player's other
 * buttons do, those that are none of the GBA's. Controls (controls.h) maps
 * the GBA's ten; here each button left over stands in a row of its own and
 * takes one function, turned with Left and Right as a line of Options is:
 * none, fast forward, the Data Capsule, MegaMan's folder, his SubChips, the
 * NaviCust, Options or Battle tilt (src/director/shortcut_run.h does them in
 * a run). Opened from Options' Game page, over whatever runs. Each turn is in
 * play and kept at once (pad.ini, keys.ini): no choice here can take a
 * button of the GBA's away, so there is nothing to confirm. */
#ifndef CW_SHORTCUTS_H
#define CW_SHORTCUTS_H

#include <SDL.h>
#include <stdbool.h>
#include <stdio.h>

void shortcuts_open(void);
bool shortcuts_shown(void);
/* Its frame (in the scene's place), its picture (drawing changes nothing),
 * Escape or a phone's Back, and a tap at canvas pixel (x, y) from the
 * picture's corner */
void shortcuts_update(void);
void shortcuts_draw(void);
void shortcuts_back(void);
void shortcuts_tap(int x, int y);
/* A shortcut's name as the screen has it (`own` PAD_FAST to PAD_ROWS - 1,
 * padmap.h; -1 none) */
const char *shortcut_name(int own);
/* The screen in a headless run's state where it is up, a line each: its tab
 * (`device` controller or keyboard), the row under the cursor (`button`, its
 * word), what it does (`does` none, fast, capsule, folder, subchip, navicust,
 * options, tilt) and how many rows there are (`buttons`); START's question
 * (`defaults` yes or no). Reads only. */
void shortcuts_describe(FILE *f);

#endif
