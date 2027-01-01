/* The Liberation mode's TEAM screen (docs/game/liberation/mode.md, The team), opened from
 * the PET's menu in Lan's HP and on a board alike: MegaMan's four places,
 * then the allies on the bench. A takes a Navi up and A on another trades
 * the two. In the HP a trade is the run's team at once; on a board the
 * bench's Navi takes the panel of the one he relieves as the PET closes
 * (lib_seats.h). Its picture in lib_team_draw.c. */
#ifndef CW_LIB_TEAM_SCREEN_H
#define CW_LIB_TEAM_SCREEN_H

#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

#include "lib_mode.h"

#define TEAM_ROWS_SHOWN 7   /* under MegaMan's own, which stays put */

typedef struct {
	bool shown, letting_go;
	bool board;              /* a board under way: its places, each Navi's HP as it stands */
	int places;              /* beside MegaMan */
	int n;                   /* the rows: the places, then the bench's allies */
	uint8_t navi[LIB_TEAM_MATES + LIB_ALLIES];   /* each row's, 0 an empty place */
	int16_t left[LIB_TEAM_MATES + LIB_ALLIES];   /* ... and his HP left on a board: 0 all of it, -1 deleted */
	int cursor, first;
	int taken;               /* the row taken up, -1 none */
	bool changed;
	int act;                 /* the HP shown are this act's */
	int t;
} LibTeamView;
extern LibTeamView TV;

void lib_team_screen_open(void);
bool lib_team_screen_shown(void);
bool lib_team_screen_update(void);   /* true while it holds the game */
void lib_team_screen_draw(void);
void lib_team_screen_shut(void);
void lib_team_screen_describe(FILE *f);

/* (liberation_pick_draw.c) The right side's card of Navi `navi` in act `act`, from
 * the picture's corner: face, HP (`left` of it, 0 all, -1 deleted),
 * weakness, battle form, command */
void lib_navi_card(int x0, int y0, int navi, int act, int left);

/* ... Navi `navi`'s face alone, 40 x 48 from (x, y) */
void lib_navi_face(int navi, int x, int y);
/* A gold word at the right of the screen's band (both screens') */
void lib_team_band(int x0, int y0, const char *s);

#endif
