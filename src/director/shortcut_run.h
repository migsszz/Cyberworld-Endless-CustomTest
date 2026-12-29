/* The shortcuts in a run (docs/game/shortcuts.md): a press on the map to
 * MegaMan's folder, his SubChips or the NaviCust, a press anywhere in the
 * run to Options, and one that turns Battle tilt on or off. On no button
 * until the player gives them one (the Shortcuts screen, shortcuts.h).
 * Fast forward and the capsule are their own (fast_forward_game.h,
 * capsule.h).
 *
 * The PET's three are BN6's own pages, and the way to one is BN6's own,
 * pressed for the player under a dark picture and run through at once: START,
 * the PET's entry, what the page asks. B on the page leads back to the
 * map the same way. */
#ifndef CW_SHORTCUT_RUN_H
#define CW_SHORTCUT_RUN_H

#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

/* The player's frame, before the game's: a press acted on, and the picture
 * on its way into the dark or out of it; none acted on where the player
 * is `visiting` online. True where the game is held still meanwhile */
bool shortcut_run_update(bool visiting);
/* The keys the game gets: ours on the way to a page and back, else the
 * player's, less those still held from before the page */
uint32_t shortcut_run_keys(uint32_t keys);
/* After each frame of the game: how far the way has come */
void shortcut_run_frame(void);
/* On the way to a page or back: its frames are run through, none shown */
bool shortcut_run_moving(void);
/* The picture is black: on that way, and till the core has made a picture
 * of where it led; and how dark it is on either side, 0 to 16 (P.fx_fade's) */
bool shortcut_run_black(void);
int shortcut_run_dark(void);
/* The game's scene left */
void shortcut_run_leave(void);
/* "shortcut off|shut|going|there|back|open PAGE frames N", N the way's last,
 * and "battletilt on|off"; reads only (docs/devtools/scenarios.md) */
void shortcut_run_describe(FILE *f);

#endif
