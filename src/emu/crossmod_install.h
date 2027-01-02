/* The player's custom Crosses in BN6's battles (docs/game/meta/custom-crosses.md): the
 * mod's MegaMan in the core's copy past the free space. BN6 keeps no
 * eleventh Cross and lists five at most, so he stands on the form of one
 * of the ROM's own that is not among them, his in every table BN6 reads by
 * the form for as long as he is listed, the ROM's put back after. The
 * tables and the code that reads them are the same in Gregar and in its
 * hacks, so it goes in the same whichever plays; what each has in them is
 * read from the core. The Arena and a shared dive's battle have none of
 * it: their cores are made from the record (xinstall_log.h) and from the
 * run's copy with crossmod_strip over it. */
#ifndef CW_CROSSMOD_INSTALL_H
#define CW_CROSSMOD_INSTALL_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "crossmod.h"

#define CROSSMOD_CLAIMS "a custom Cross (crossmod_install.c)"

typedef struct {
	CrossmodKind kind;
	CrossmodCharged charged;
	uint8_t rate;               /* his charged shot's damage an Attack, 0 as it is */
	CrossmodHeld chips;         /* what a held chip charges, */
	CrossmodHolding holds;      /* ... which where it is his mod's own, and his special on B and back */
	CrossmodSpecial special;
	bool armed;                 /* his pictures have an arm of his own to shoot with */
	CrossmodReach reach;        /* where his head, arm and blade are */
	const CrossmodSprite *sprite;
	const CrossmodSprite *sparks, *thrown, *flown;   /* his charge's, his shield's and his charged attack's (crossmod_effect), NULL none */
	const CrossmodSprite *boss[CROSSMOD_BOSS];       /* what each of `moves` sends, by its place, NULL none */
	const uint8_t *moves;       /* his others, CrossmodCharged: an encounter's `nmoves`, or (0) a player's character's CROSSMOD_ONS */
	int nmoves;
	const uint8_t *face;        /* the emotion window, crossmod_face's, and its palette, 0x20 (NULL: MegaMan's) */
	const uint8_t *face_pal;
	const uint8_t *row, *row_pal;   /* CROSSSELECT's row, as crossselect_custom takes it (kept by the caller) */
} CrossmodPut;

/* The most the next sprite may take (0: no room for one in this build) */
size_t crossmod_room(void);
/* The k-th (of CROSSSELECT_CUSTOMS) put in, once, after every other install;
 * false where the ROM's code is not as expected or a hook found no place
 * (nothing of it then plays) */
bool crossmod_install(int k, const CrossmodPut *put);
/* One in MegaMan's place for the run, his plain self: his battle sprite and
 * arm, his charges (BN6's MegaMan's otherwise: no element, weakness nor
 * bonus), his emotion windows by mood, his sprite on the field and his
 * portrait, each NULL where he has none and MegaMan's stays. In a Cross
 * he wears his own body in its colour (crossmod_tint), what it does the
 * Cross's; a Soul and Beast Out are MegaMan's as ever. NULL: MegaMan again. Any
 * number of times, the last before given back first; false, MegaMan in
 * his place, where crossmod_install would be. */
#define CROSSMOD_CALLED 7          /* as long as MegaMan's, for BN6's lines to hold it */
#define CROSSMOD_MOODS_SHOWN 5   /* BN6's faces 0-4: as he is, angry, worn out, Full Synchro, dark */
typedef struct {
	CrossmodPut put;             /* (its row and its one face unread) */
	const uint8_t *faces[CROSSMOD_MOODS_SHOWN], *pals[CROSSMOD_MOODS_SHOWN];
	const CrossmodSprite *field, *mug;
	uint8_t name[CROSSMOD_CALLED];   /* his name where BN6's own lines say MegaMan, in its letters, */
	int letters;                   /* ... this many: 0 for MegaMan's */
	bool battle;                   /* for one battle: who stands on the field, and his portrait, stay as they are */
} CrossmodHero;
bool crossmod_hero(const CrossmodHero *h);
/* A run's whose file is gone, MegaMan in his place: BN6's field sprite where his was, which a checkpoint still names */
void crossmod_hero_gone(void);
/* The most his sprites may take: in battle, on the field, in a chat box */
#define CROSSMOD_HERO_BATTLE 0x30000u
#define CROSSMOD_HERO_FIELD  0x18000u
#define CROSSMOD_HERO_MUG    0x1000u
#define CROSSMOD_EFFECTS     0xC000u   /* ... and the two together */
/* A form's moves in the cartridge's place of a hack's: its loadout (BN6_FORM_LOADOUTS), element and weakness, and no passive */
typedef struct { uint8_t loadout[6], element, weakness; } CrossmodMoves;
/* For one battle a Navi in his own body (navi_body.h), the run's character out of it, or for the run: BN6's Cross form `form` or, 0, a Soul, whose
 * powers, weakness and charges stay the form's. crossmod_hero ends it. */
typedef struct {
	CrossmodSprite sprite;
	uint8_t arms[0x44];          /* where his arm is, BN6_ARM_RECORD */
	uint8_t face[3][CROSSMOD_FACE_BYTES], face_pal[3][0x20];   /* his emotion window: as he is, worried, in Full Synchro; */
	int faces;                   /* ... the first 1 of them, all 3, or none: his form's stays */
	const CrossmodMoves *moves;  /* his own in the form, NULL for the form's */
	bool dives;                  /* for the run, not a battle: on the field too, and in a chat box, by his name */
	CrossmodSprite field, mug;
	uint8_t name[CROSSMOD_CALLED];
	int letters;
} CrossmodBody;
bool crossmod_body(const CrossmodBody *b, uint32_t form);
/* ... where its sprite goes, for one that draws from elsewhere in the cartridge */
uint32_t crossmod_body_at(void);
/* A buddy's battle sprite (buddy_field.h): a room of its own past the character's, and where BN6 takes MegaMan's for `object` from
 * it (false: too large, or not ready; NULL none) */
#define CROSSMOD_MATE_ROOM 0x24000u
uint32_t crossmod_mate_at(void);
bool crossmod_mate(const CrossmodSprite *s, bool (*is_him)(uint32_t object));
/* One of the player's characters against MegaMan (rival_field.h), side 1's first player for the battles till the next call: his body
 * in the buddy's room, his charged attack, no Cross and no face. NULL: nobody. False where crossmod_install would be, or too large */
#define CROSSMOD_RIVAL_CALLED 9   /* his name in BN6's letters, as `name` of crossmod_rival_name, and where it is as an archive of one */
bool crossmod_rival(const CrossmodPut *put);
/* ... and whether his own shield and his own combo play */
bool crossmod_rival_shields(void);
bool crossmod_rival_combo(void);
uint32_t crossmod_rival_name(const uint8_t *name, int n);
/* The Crosses CROSSSELECT is to list (bit i Cross i, CROSSSELECT_CUSTOM
 * on theirs): each of them given a place, the ones they had given back */
void crossmod_listed(uint16_t five);
/* `rom`, a copy of the core's, `size` bytes, as if it had never been put in */
void crossmod_strip(uint8_t *rom, size_t size);

#endif
