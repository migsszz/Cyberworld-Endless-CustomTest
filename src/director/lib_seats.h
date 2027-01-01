/* The Liberation mode's team as a board has it (liberation_seat.c), for the
 * team's screen (lib_team_screen.c): whether a board is under way, what an
 * ally off it has left this mission (0 all of it, -1 deleted), and the
 * change asked for, each place's Navi, made once the PET is closed and
 * MegaMan's phase goes on. */
#ifndef CW_LIB_SEATS_H
#define CW_LIB_SEATS_H

#include <stdbool.h>
#include <stdint.h>

#include "liberation_board.h"

bool lib_seats_open(void);
int lib_seats_left(int navi);
/* Whether `navi` can take place `k`: not the one in play's where he has had
 * his move this phase */
bool lib_seats_fits(int k, int navi);
void lib_seats_want(const uint8_t navi[LIB_TEAM]);

#endif
