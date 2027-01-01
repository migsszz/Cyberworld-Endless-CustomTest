/* Who may dive in MegaMan's place, and him put there (docs/game/meta/
 * custom-crosses.md, The games' own Navis): MegaMan, then the Navis the
 * games let be played whom the ROMs here have (BN6's five and, with BN5's,
 * its twelve), then the player's own (custom_hero.h). One of the games' is
 * in his own body for the whole run, on the field too, and in the Cross or
 * the Soul he lends MegaMan from each battle's first Custom screen on, as
 * in a liberation's battle (lib_body.h); so he takes no other form, and a
 * run of his is on Programs (run_formless). */
#ifndef CW_RUN_HERO_H
#define CW_RUN_HERO_H

#include <stdbool.h>
#include <stdint.h>

/* How many may; the first of them are the games', MegaMan among them: those below run_hero_base() */
int run_hero_count(void);
int run_hero_base(void);
/* The k-th: his number for run.character (0 MegaMan), his Navi (liberation_board.h's MATE_*, 0 none of the games'), his place among the
 * player's own (-1 none of them), and his name */
uint32_t run_hero_id(int k);
int run_hero_mate(int k);
int run_hero_custom(int k);
const char *run_hero_name(int k);
/* The place of number `id`, -1 none any more */
int run_hero_at(uint32_t id);
/* The one the last run had, 0 MegaMan, and the next setup to start on the k-th */
int run_hero_last(void);
void run_hero_dived(int k);
/* The run's character's Navi, 0 MegaMan or one of the player's own */
int run_hero_navi(void);
/* Him in MegaMan's place on the game's core: as a run's scene begins, after every install, and again after another's battle */
void run_hero_wear(void);

#endif
