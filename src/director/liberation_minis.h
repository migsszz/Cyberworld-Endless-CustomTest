/* The minibosses of a liberation's board (docs/game/liberation/overview.md,
 * Minibosses): Navis who hold a panel of their own off the way, each with
 * his HP on the board, his reach and a battle as the Darkloid's is. The
 * Darkloid alone is the goal: one left standing costs nothing, one deleted
 * pays Order Points and a chip for the phases he took. */
#ifndef CW_LIBERATION_MINIS_H
#define CW_LIBERATION_MINIS_H

/* How many this layer's board is to have: none at the second act, one at
 * the third, two at the fourth and so on, more past the net's first cycle and by the threat,
 * LIB_MINIS at most */
int lib_minis_due(void);
/* The board made in act `act`: who each of them is (LB.navi) */
void lib_minis_named(int act);
/* Those standing */
int lib_minis_left(void);

#endif
