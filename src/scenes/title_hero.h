/* The games' own divers as NAVI SELECT shows them (title_navi.h): MegaMan in
 * his colours (looks.h), and the Navis of run_hero.h by their own games'
 * pictures. `navi` is liberation_board.h's MATE_*, 0 MegaMan. */
#ifndef CW_TITLE_HERO_H
#define CW_TITLE_HERO_H

#include <SDL.h>

/* MegaMan's colours read, as the page opens */
void title_hero_open(void);
/* `navi` in his stance, and a frame of it: MegaMan shoots after a while */
void title_hero_stands(int navi);
void title_hero_step(void);
/* his portrait, its corner at (x, y), kept in `in` */
void title_hero_face(int navi, int x, int y, SDL_Rect in);
/* who stands, his feet `up` over the foot of `in`, or as far down as his head needs, and kept in it; `aside` to the left where
 * his head comes higher than `clear` under its top */
void title_hero_body(SDL_Rect in, int up, int clear, int aside);

#endif
