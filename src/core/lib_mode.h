/* The Liberation mode (docs/game/liberation/mode.md): a run of nothing but
 * Liberation Missions. Lan's HP is its base: MegaMan starts there, every
 * mission leaves from its pink pad and every board won leads back to it.
 * Between two he shops, takes requests and pulls (allies, chips, NaviCust
 * programs), and his team, five with him, is the player's own from the
 * allies recruited, the others on a bench. What the run keeps of it is
 * here, from its state alone; no ROM and no RAM. */
#ifndef CW_LIB_MODE_H
#define CW_LIB_MODE_H

#include <stdbool.h>
#include <stdint.h>

#include "run.h"

#define LIB_TEAM_MATES 4   /* the team's places beside MegaMan */
_Static_assert(sizeof ((Run *)0)->lib_team == LIB_TEAM_MATES, "a place a teammate");

static inline bool run_liberation(void) { return run.mode == RUN_LIBERATION; }

/* Mission `mission` (1 on) is a dark layer's depth, its act's second: one
 * an act, harder each time, the endless net's acts again past the sixth;
 * and the mission a depth is, or the next one after it. */
int lib_mission_depth(int mission);
int lib_depth_mission(int depth);

/* The allies, numbered 0 on: BN5's twelve, then BN6's five Cross Navis.
 * `navi` is BN5's own number for him (liberation_board.h's MATE_*), -1 and
 * 0 where there is none. */
#define LIB_ALLIES 17
int lib_ally_index(int navi);
int lib_ally_navi(int index);

bool lib_recruited(int navi);
int lib_recruits(void);   /* how many */
/* An ally recruited: into the team while it has a place, else the bench. */
void lib_recruit(int navi);

/* The team beside MegaMan, by place; how many. */
int lib_team_set(uint8_t navi[LIB_TEAM_MATES]);
bool lib_in_team(int navi);
/* `navi` into place `place` (the one there to the bench, or to the place
 * `navi` leaves), 0 empties it. No hole is left between two. */
void lib_team_put(int place, int navi);

/* What the next board is made for: the team and the allies as they stand
 * when MegaMan leaves for it, kept with the run, so a CONTINUE makes the
 * same board whatever he changed since. */
void lib_board_note(void);
int lib_board_team(uint8_t navi[LIB_TEAM_MATES]);
bool lib_board_ally(int navi);

/* ---- the pull (docs/game/liberation/mode.md, The pull) ---- */

enum { PULL_ALLY, PULL_CHIP, PULL_PROGRAM, PULL_KINDS };
enum { PULL_ZENNY, PULL_BUGFRAGS, PULL_PAYS };
#define PULL_SURE 5   /* an ally at least every so many pulls */
#define PULL_FREE 3   /* a run's first pulls cost nothing: its first team */

/* What one costs at `depth` (a mission's pay buys some three), and its odds
 * in percent, `left` allies still to find: none left, their share the
 * chips'. */
int lib_pull_cost(int pay, int depth);
int lib_pulls_free(void);   /* the free ones left */
void lib_pull_odds(int pay, int left, int odds[PULL_KINDS]);
/* The next pull's seed: the run's and its count, so a CONTINUE's is the
 * same one; and whether the next is an ally for sure */
uint32_t lib_pull_seed(int pay);
bool lib_pull_sure(int left);
/* The kind a roll of 0-99 is */
int lib_pull_kind(int pay, int left, int roll);
void lib_pulled(int kind);

#endif
