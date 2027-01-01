/* What a mod's character has built in (docs/game/meta/custom-crosses.md,
 * Full): its package's limits and what its script gives him as a battle
 * begins, read as words (nothing of it is run). A run on Full has them
 * (run_full): src/emu/navi_traits.h, src/director/full_navi.h. */
#ifndef CW_CROSSMOD_TRAITS_H
#define CW_CROSSMOD_TRAITS_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

enum { TRAIT_ARMOR = 1, TRAIT_FLOAT = 2, TRAIT_AIR = 4, TRAIT_SHIRT = 8, TRAIT_BARRIER = 16, TRAIT_SHIELD = 32,
	TRAIT_TWICE = 64,         /* every hit takes twice its HP */
	TRAIT_NO_POISON = 128,    /* poison panels take none */
	TRAIT_BUGS = 256,         /* bugs of his own each battle, two good and a bad one */
	TRAIT_NO_DARK = 512,      /* no DarkChips */
	TRAIT_DARK_HEALS = 1024   /* a battle with a DarkChip used gives HP and takes no max HP */
};

typedef struct {
	unsigned has;              /* TRAIT_* */
	int8_t hand, mega, giga;   /* past BN6's own: the Custom screen's chips, the folder's MegaChips and GigaChips */
	uint8_t dark;              /* DarkChips held from the start */
	uint8_t weak;              /* the elements that strike him twice as hard, 1 << BN6's (1 Fire, 2 Aqua, 3 Elec, 4 Wood) */
	uint8_t hp;                /* the HP he begins with for MegaMan's 100 */
} CrossmodTraits;

/* ... by the mod's package and script (either NULL for none) */
void crossmod_traits_of(const char *toml, const char *lua, CrossmodTraits *t);
/* ... by its file (crossmod.c); false where it is none of the mods' */
bool crossmod_traits(const char *path, CrossmodTraits *t);
/* Whether there is anything in them */
bool crossmod_traits_any(const CrossmodTraits *t);
/* ... each a row, its name ("Custom+3") and what it is in a few capitals: how many there are, `most` of them written */
#define TRAIT_ROWS 20
typedef struct { char name[16]; const char *how; } TraitRow;
int crossmod_traits_rows(const CrossmodTraits *t, TraitRow *out, int most);
/* ... and their names, each after a comma: "50 HP, 2x damage, SuperArmor" */
const char *crossmod_traits_say(char *buf, size_t n, const CrossmodTraits *t);

#endif
