/* The player's characters who dive in MegaMan's place (docs/game/meta/
 * custom-crosses.md): the Hub OS characters whose Character is on on Options'
 * Mods page (cross_choice.h), one of them chosen as a run is set up
 * (run.character). The run keeps him by his file's name, so he dives as
 * long as it is there, whatever the page says since. */
#ifndef CW_CUSTOM_HERO_H
#define CW_CUSTOM_HERO_H

#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

#include "crossmod.h"
#include "crossmod_traits.h"
#include "crossmod_install.h"

/* Their files looked for again: the setup, as it opens */
void custom_hero_look(void);
/* How many dive; the k-th's number for run.character (0 none such,
 * MegaMan), and the place of the one with a number, -1 none */
int custom_hero_count(void);
uint32_t custom_hero_id(int k);
int custom_hero_at(uint32_t id);
/* Those whose Enemy is on, by number, into `id`: how many */
#define CUSTOM_FOES 64
int custom_hero_foes(uint32_t id[CUSTOM_FOES]);
/* ... and those whose Buddy is */
int custom_hero_buddies(uint32_t id[CUSTOM_FOES]);
/* The k-th's file, "" none */
const char *custom_hero_file(int k);
/* The k-th's name, and what his charged attack is (read the first time it is asked) */
const char *custom_hero_name(int k);
const char *custom_hero_strong(int k);
/* ... and which chips charge as A is held, and into what ("" none do) */
const char *custom_hero_held(int k);
/* ... and what his mod has built in, NULL where there is nothing (a run on Full) */
const CrossmodTraits *custom_hero_traits(int k);
/* The one the last run had, -1 MegaMan; and the next setup to start on the k-th */
int custom_hero_last(void);
void custom_hero_dived(int k);
/* Him in MegaMan's place on the game's core, or MegaMan again (0, or a
 * file that is gone): as a run's scene begins, after every install */
void custom_hero_wear(uint32_t id);
/* ... and another for one battle, the field's as it is (false: nothing
 * changed), until custom_hero_wear puts the run's own back */
bool custom_hero_fight(uint32_t id);
/* ... and a Navi of the games' in his own body, in `form` (crossmod_body) */
bool custom_hero_body(const CrossmodBody *b, uint32_t form);
/* ... and him for the run, by `name`: till custom_hero_wear. run.character has a Navi's number for him, below any file's (run_hero.h) */
#define CUSTOM_HERO_IDS 0x100u
bool custom_hero_dive(const CrossmodBody *b, uint32_t form, const char *name);
/* `name` as BN6's own lines have room for it, in its letters: how many */
int custom_hero_called(const char *name, uint8_t out[CROSSMOD_CALLED]);
/* ... and one against MegaMan (crossmod_rival), 0 nobody: how he fights, what his mod has built in and what he is called, till the next */
typedef struct {
	CrossmodCharged charged;
	CrossmodHeld held;     /* what a chip held charges for him */
	uint8_t element;       /* his mod's (CrossmodElement) */
	CrossmodTraits traits;
	const char *name;
	CrossmodHolding holds;   /* ... which, where it is his mod's own, and his special on B and back */
	CrossmodSpecial special;
	uint8_t moves[CROSSMOD_BOSS];   /* an encounter's (crossmod.h; a character's others, CROSSMOD_ONS), */
	int nmoves;            /* ... 0 a player's character, or one whose moves are not known here */
	CrossmodRanked rank;   /* ... and how strong its rank is */
} HeroRival;
/* (`tier` 0 to 2 and `hp` what an encounter's rank goes by: V1; V2, or V3 where the place has its HP; SP) */
bool custom_hero_rival(uint32_t id, int tier, int hp, HeroRival *out);
/* Whether `id` is an encounter: no body of his own on the field, and never one who dives */
bool custom_hero_encounter(uint32_t id);
/* ... who was put in last, NULL where MegaMan dives */
const char *custom_hero_worn(void);
/* Who dives in the run, a line of the state where he is not MegaMan */
void custom_hero_describe(FILE *f);
/* A character's file by his number wherever it is, as the run keeps him
 * (false: gone); his portrait and his sprite on the field, each made into
 * `out` (freed by the caller), false where the mod has none or it is past
 * `most` bytes */
bool custom_hero_path(uint32_t id, char *path, size_t n);
bool custom_hero_field(const char *path, size_t most, CrossmodSprite *out);
bool custom_hero_mug(const char *path, CrossmodSprite *out);
/* Whether `file` was to dive and could not be drawn as BN6 draws MegaMan */
bool custom_hero_failed(const char *file);

#endif
