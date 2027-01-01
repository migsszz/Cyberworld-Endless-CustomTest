/* The player's characters who dive in MegaMan's place (docs/game/meta/
 * custom-crosses.md): the Hub OS characters set to Character on Options'
 * Mods page (cross_choice.h), one of them chosen as a run is set up
 * (run.character). The run keeps him by his file's name, so he dives as
 * long as it is there, whatever the page says since. */
#ifndef CW_CUSTOM_HERO_H
#define CW_CUSTOM_HERO_H

#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

/* Their files looked for again: the setup, as it opens */
void custom_hero_look(void);
/* How many are there; the k-th's number for run.character (0 none such,
 * MegaMan), and the place of the one with a number, -1 none */
int custom_hero_count(void);
uint32_t custom_hero_id(int k);
int custom_hero_at(uint32_t id);
/* The k-th's file, "" none */
const char *custom_hero_file(int k);
/* The k-th's name, and what his charged attack is (read the first time it is asked) */
const char *custom_hero_name(int k);
const char *custom_hero_strong(int k);
/* ... and which chips charge as A is held, and into what ("" none do) */
const char *custom_hero_held(int k);
/* The one the last run had, -1 MegaMan; and the next setup to start on the k-th */
int custom_hero_last(void);
void custom_hero_dived(int k);
/* Him in MegaMan's place on the game's core, or MegaMan again (0, or a
 * file that is gone): as a run's scene begins, after every install */
void custom_hero_wear(uint32_t id);
/* ... who was put in last, NULL where MegaMan dives */
const char *custom_hero_worn(void);
/* Who dives in the run, a line of the state where he is not MegaMan */
void custom_hero_describe(FILE *f);
/* Whether `file` was to dive and could not be drawn as BN6 draws MegaMan */
bool custom_hero_failed(const char *file);

#endif
