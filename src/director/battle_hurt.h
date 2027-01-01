/* What a blow in battle takes. Every HP a battle takes, MegaMan's and the
 * enemies', a hit's, a poison panel's or a NaviCust bug's, passes one
 * instruction of BN6's (object_subtractHP, BN6_SUBTRACT_HP), and an address
 * takes one hook: battle_hurt.c holds it for each part with a say in it,
 * asked in this order: the player's own scale (assist_run.c), a guard that
 * keeps the one who fights alive (liberation_battle.c), and the watch over a
 * duel (encounter.c). With none of them the hook is off, and BN6 runs as it
 * is. */
#ifndef CW_BATTLE_HURT_H
#define CW_BATTLE_HURT_H

#include <stdbool.h>
#include <stdint.h>

typedef struct {
	uint32_t object;   /* whose HP: a battle object of BN6's */
	uint32_t hp;       /* ... as it stands, above 0 */
	uint32_t dealt;    /* the damage as BN6 worked it out, above 0 */
	uint32_t taken;    /* ... and what the blow will take of it, each part's to change */
} Blow;

/* The hooks a watch that spares MegaMan ends his battle with, once (idle
 * until then) */
void battle_hurt_install(void);
/* ... and its hook on or off once MegaMan's traits are others (navi_traits.h) */
void battle_hurt_settle(void);

/* All set between frames. The share of a blow MegaMan takes and the one his
 * enemies take, in percent: 100 and 100 BN6's. What a blow leaves of a point
 * counts at the next, so a drain of one HP at a time is scaled too. */
void battle_hurt_scale(int taken, int dealt);
/* A guard on every blow, NULL for none */
void battle_hurt_guard(void (*guard)(Blow *b));
/* A watched battle: MegaMan's hits told (EV_MEGAMAN_HIT, by what BN6 dealt,
 * whatever he takes of it), and with `spare` his deleting blow taken short
 * (battle_spare.h); and its end, whether that blow came */
void battle_hurt_watch(bool spare);
bool battle_hurt_unwatch(void);

#endif
