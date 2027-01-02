/* A custom Cross's or character's own moves past MegaMan's (crossmod_install.c,
 * which has the tables and who is who): his gun for the buster, his saber's
 * slashes for a sword chip held, his shield on B and Left, thrown by B
 * again, and his own sparks as he charges. Each from the mod's own pictures
 * (CROSSMOD_MOVE_*), in BN6's hits, guard and objects; its rules are
 * docs/game/meta/custom-crosses.md's, what it stands on
 * docs/rom/custom-crosses.md's (His own moves). */
#ifndef CW_CROSSMOD_KIT_H
#define CW_CROSSMOD_KIT_H

#include <stdbool.h>
#include <stdint.h>

#include "crossmod.h"
#include "crossmod_strike.h"
#include "crossmod_install.h"
#include "hook.h"

typedef struct {
	CrossmodMove moves[CROSSMOD_MOVES];
	int slash;                /* his charged slash's animation, -1 none: the combo's last */
	const CrossmodStrike *strike;   /* his own charged attack, NULL none */
	uint32_t flown;           /* ... where the sprite of what leaves him by it is */
	const CrossmodStrike *boss[CROSSMOD_BOSS];   /* ... an encounter's moves in its place, `nboss` of them (0: a held chip's and B and back's, CROSSMOD_ON_CHIP), */
	uint32_t sent[CROSSMOD_BOSS];   /* ... and where the sprite of what each sends is */
	int nboss;
	CrossmodHolding holds;    /* the chips he charges, */
	CrossmodSpecial special;  /* ... and his special */
	uint32_t sparks, thrown;  /* where the sprites of his charge and of his shield in the air are, 0 none */
} CrossmodKit;

#define KIT_SIZE 0x40u
#define KIT_HOLD 0x28u            /* ... and a held chip's (crossmod_hold.h) */
#define KIT_POWER 0x10u           /* ... where the routine of his own charged attack's is in it */
/* Its code at `at` and its hooks, once: false where BN6's own is not as
 * expected or a hook finds no place. `rules` the one an object fights as by
 * its side's form, `looks` the one it is drawn as, -1 none */
bool kit_install(uint32_t at, int (*rules)(uint32_t object), int (*looks)(uint32_t object));
/* The `k`-th's (NULL: he is gone) */
void kit_known(int k, const CrossmodKit *kit);
/* Whether he has a shield, and a combo, that play */
bool kit_shields(int k);
bool kit_combo(int k);
/* ... BN6's power attack on his B and back, 0 none of his own */
uint8_t kit_left(int k);
/* ... and a charged attack of his own (BN6_POWER_UNUSED5's) */
bool kit_strikes(int k);

/* All of his at once: his moves, his sparks and what he throws written from `at` on (up to `most` bytes); where they end */
uint32_t kit_put(int k, const CrossmodPut *put, uint32_t at, uint32_t most);
/* ... as they are, and whose object `he` fights as (-1 nobody's) */
const CrossmodKit *kit_of(int k);
int kit_whose(uint32_t he);

/* ... and an encounter's next one: its place in its moves, and the panel it is for (a star's, his own next one), 1 to 6 and 1 to 3 */
void kit_boss_next(int move, int x, int y);

/* The one who fights by himself (crossmod_rival's, or a buddy of the games' alone) is beside MegaMan, not against him: `is` whether `object` is he and `stats`
 * where his NaviStats are, NULL against him. His keys each iteration before BN6 has them, as BN6's own are seen for a side */
typedef struct { bool (*is)(uint32_t object); uint32_t (*stats)(void); } CrossmodBeside;
void kit_beside(const CrossmodBeside *b);
bool kit_has_beside(void);
bool kit_is_beside(uint32_t object);
void kit_beside_keys(uint32_t he, uint16_t keys);
/* ... and whoever's buster's Attack, 1 to 5 */
uint32_t kit_attack_of(uint32_t he);

/* A call of BN6's in this frame of the attack, after those already asked for: r0 to r4, r6 and r7 (the attack's variables) as written in it */
typedef struct { uint32_t fn, r[5], r6, r7; } KitCall;
KitCall *kit_call(uint32_t fn, uint32_t r0);
/* ... a frame's begun from a hook (r5 he, r7 his attack's variables), and the next of them gone to, `back` where it comes back: false none left */
void kit_calls(const HookRegs *r);
bool kit_calls_next(HookRegs *r, uint32_t back);
/* An attack of his own begun in `r7`, strike `i` of `boss` (`power` its damage, 0 its own): its family */
uint8_t kit_strike_set(uint32_t r7, int i, int power);
#define KIT_ONE_PANEL 0x5Du        /* a sword's hit's second parameter: its one panel, unseen */
#define KIT_COUNTERS  0x1Eu        /* ... and in its damage's high half what it counters by */
enum { KIT_SOUND_THROWN = 0xCE, KIT_SOUND_SPARK = 0x94, KIT_SOUND_FLAME = 0x12B, KIT_SOUND_BLOW = 0x187, KIT_SOUND_RIDE = 0x187, KIT_SOUND_BLAST = 0x187, KIT_SOUND_BLESSES = 0x8A };
/* The sprite BN6 is about to load (BN6_SPRITE_WORD) where it is one of these, 0 BN6's own */
uint32_t kit_sprite_of(const HookRegs *r);
/* (r7 the attack a held chip of his sets up, r0 its family: a sword's his combo) */
void kit_combo_set(HookRegs *r);

#endif
