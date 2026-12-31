/* The player's custom Crosses (docs/game/meta/custom-crosses.md): the Hub OS
 * characters of theirs that are on in Options' Add-ons page (cross_choice.h),
 * Crosses past the ten of the games. Put in once, as the core starts, so a
 * change plays from the next start. */
#ifndef CW_CUSTOM_CROSS_H
#define CW_CUSTOM_CROSS_H

#include <stdbool.h>

/* Read and put in, each that is on: after every other install */
void custom_cross_install(void);
/* Their names and strengths known before the core starts (powers.h): the title's setup offers them */
void custom_cross_ready(void);
/* Whether this build has room for any at all */
bool custom_cross_here(void);
/* Whether `file`, on or off, is so only from the next start, and whether
 * it is on and could not be put in at this one */
bool custom_cross_waits(const char *file);
bool custom_cross_failed(const char *file);
/* The player's characters, in the folder chosen and then among the ROMs (crossmod_each) */
bool custom_cross_each(bool (*take)(const char *path, void *user), void *user);

#endif
