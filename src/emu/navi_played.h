/* A Navi BN6 lets be played, in MegaMan's place in battle as himself
 * (docs/rom/navis.md, The Navis BN6 lets be played): the player's kind has
 * an AI for each of them, 1-5 Gregar's, 6-10 Falzar's and 11 ProtoMan, his
 * body, his element, his sync window and his own attacks, and takes who he
 * is from his side's NaviStats. Only that and his own moves are written
 * there, in the battle's copy: HP, buster, NaviCust and folder stay the
 * run's. */
#ifndef CW_NAVI_PLAYED_H
#define CW_NAVI_PLAYED_H

#include <stdbool.h>

enum { NAVI_PLAYED_HEAT = 1, NAVI_PLAYED_CHARGE = 5, NAVI_PLAYED_PROTO = 11, NAVI_PLAYED_LAST = 11 };

/* `navi` in every battle from the next on, 0 MegaMan; false where the hook was refused. A battle over a link is MegaMan's */
bool navi_played(int navi);
/* Whether the hook they are set from is in, put there at the first call (navi_powers5.h's too) */
bool navi_played_hooked(void);

/* What he does on a button, a power attack of BN6's (BN6_POWER_ATTACKS), 0xFF none: B held, B and back, and A held with a chip */
typedef struct { int charged, left, chips; } NaviPlayedMoves;
NaviPlayedMoves navi_played_moves(int navi);

#endif
