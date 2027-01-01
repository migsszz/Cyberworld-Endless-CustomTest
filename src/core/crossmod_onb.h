/* A character made for OpenNetBattle, the engine the Hub OS grew from
 * (docs/game/meta/custom-crosses.md): it has no package.toml, its script
 * says the same, and its animations go by older names. crossmod.c reads it
 * as one of the Hub OS's by what is here. The script is never run. */
#ifndef CW_CROSSMOD_ONB_H
#define CW_CROSSMOD_ONB_H

#include "crossmod.h"

/* The package its script stands for, as package.toml's lines, with
 * "engine" ONB_ENGINE and its battle files' names; NULL where it is no player's.
 * The caller frees it. */
#define ONB_ENGINE "OpenNetBattle"
char *onb_package(const char *lua);

/* Its states by the Hub OS's names, the arm of a swing, a picture of its
 * own there, put in his hand */
void onb_states(Crossmod *m);
/* The same of a Hub OS mod whose one swing has its arm apart, in the states "HILT" and "HAND" (Kunoichi's) */
void swings_held(Crossmod *m);

/* The states of its emotion windows, one under another in a sheet of `w` by
 * `h` with no animation beside it: an animation's text */
#define ONB_MOODS_TEXT 900
void onb_moods(int w, int h, char text[ONB_MOODS_TEXT]);

#endif
