/* The ROM hacks of BN6 that can stand in BN6's slot, each by the exact file
 * its patch makes of an unmodified Gregar (docs/rom/rom-hacks.md). A hack
 * keeps BN6's own tables where Gregar has them and its additions past the
 * cartridge's 8 MB, where the engine otherwise keeps its own data, so only
 * a build with the wide layout (CW_BN6_WIDE, free_space.h) knows any. */
#ifndef CW_ROM_HACK_H
#define CW_ROM_HACK_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define ROM_HACK_CROSSES 5

/* A Cross of a hack, in the place of Gregar's of the same number (1-5,
 * HeatCross's flag on): the form it becomes, its element (a chip's: 0
 * none, 1 Fire, 2 Aqua, 3 Elec, 4 Wood) and what hits it twice as hard,
 * all read off its tables by form, and what it gives where that is known */
typedef struct {
	const char *name;
	int form, element;
	const char *weak, *strong;
	uint32_t tint;        /* the colour a character of the player's own takes in it (crossmod_tint), 0xRRGGBB, by our eye */
} RomHackCross;

/* A Navi of a hack in the place of the cartridge's of the same number
 * (guardians.h): how he is called, his title and its colour, and the window
 * a face of him is cut from (portrait.c), its top left from his feet; both
 * 0 where the hack draws his face itself */
typedef struct {
	int navi;
	const char *name, *epithet;
	unsigned char r, g, b;
	int8_t wx, wy;
	int body;             /* his battle sprite's number in list 2 where his record names one that draws nothing, else 0 */
} RomHackNavi;

/* A stretch of the cartridge's 8 MB, from the last one's end to `end`: the
 * parts of the hack that need its changes there (a bit each of
 * rom_hack_parts.h's HackPart; any of them brings them), the songs' table,
 * row by row, or none, as it is in any */
enum { HACK_SPAN_SONGS = 0xFE, HACK_SPAN_ALWAYS = 0xFF };
typedef struct { uint32_t end; uint8_t parts; } RomHackSpan;
/* ... and a stretch of it alone */
typedef struct { uint32_t from, end; } RomHackRange;
/* A pose of MegaMan's by its number in his battle sprite, and the hack's own
 * to stand for it where the cartridge's Crosses ask for it */
typedef struct { uint8_t pose, by; } RomHackPose;

/* A charged shot of its Crosses, by MegaMan's attack (BN6_POWER_ATTACKS'
 * number), and its damage against the cartridge's enemies: `base` and `each`
 * more an Attack, a hit */
typedef struct { uint8_t power, base, each; } RomHackShot;

typedef struct RomHack {
	const char *name, *sha1;
	const char *code;     /* the header's game code, its cartridge's own */
	size_t size;          /* the patched file's bytes, more than a cartridge's 8 MB */
	size_t patch_size;    /* its .ips file's (rom_patch.h) */
	const char *folder;   /* its saves' own folder in the data folder: no run or state of another ROM's fits it */
	const char *title;    /* what its cartridge is called on the ROMs screen */
	RomHackCross crosses[ROM_HACK_CROSSES];
	uint32_t title_tiles, title_map, title_pal;   /* its title picture's file offsets (RomLayout.title's bg_ ones) */
	/* the colours (a bit an index) of MegaMan's armour, suit and accent in his battle body, his field sprite, his chat
	 * box's face and the emotion window's (look_apply.h's LOOK_SPRITE_ order) */
	uint16_t look[4][3];
	const RomHackNavi *navis;   /* to a navi of 0 */
	const uint16_t *chips;      /* the chip records it made its own where the engine lays another game's chip or art, to 0 */
	const uint16_t *attacks;    /* ... those of them any of its code strikes with, no chip of its own, to 0 */
	const uint16_t *sounds;     /* the cartridge's empty song slots its own code plays a sound of its own from, to 0 */
	const uint32_t *splits;     /* its code's own copies of the cartridge's split of a chip entry at nine bits (xchips_wide.c), to 0 */
	const RomHackSpan *map;     /* which part each stretch it changes is, to an end of 0 */
	uint32_t sprites_first, sprites_end, sprite_none;   /* the sprites' lists, a word each, and the word of a place in them with no sprite */
	const RomHackRange *cross_sprites;   /* ... those of them its Crosses draw from, {0, 0} last, */
	const RomHackRange *cross_worn;      /* ... and those one wears, the hack's wherever its Crosses play */
	const RomHackPose *poses;            /* {0, 0} last */
	const RomHackShot *shots;            /* to a power of 0 */
	uint8_t mark;              /* its byte at ROM_HACK_MARK */
	const char *beast;         /* its Beast Out in no Cross, by name */
} RomHack;

/* Where two hacks of one size differ: the form of Beast Out in no Cross,
 * the literal at 0x080293E0 */
#define ROM_HACK_MARK 0x0293E0u

/* The one with this game code and size and `mark` at ROM_HACK_MARK (-1 not
 * read), or the first of the size where none has it; NULL for none. Its
 * SHA-1 is still to be checked */
const RomHack *rom_hack_of(const char code[4], long size, int mark);
/* The i-th known, NULL past the last */
const RomHack *rom_hack_at(int i);

/* The other version of `hack`: the known one of its size, which has the
 * same code and all of its forms, and lists five others; NULL for none */
const RomHack *rom_hack_twin(const RomHack *hack);

/* Whether Cross `cross` (1-10) can be listed as far as the ROM goes: not a
 * hack's other version's where one plays alone (rom_hack_parts.h) */
bool rom_cross_there(int cross);

/* The hack whose Crosses are in play (rom_hack_parts.h): its own Cross `cross` (1-5), or its
 * twin's (6-10, in the place of Falzar's) while both play as one, else NULL */
const RomHackCross *rom_hack_cross(int cross);
/* The hack whose Enemies are in play: its own Navi `navi`, NULL where the cartridge's stays */
const RomHackNavi *rom_hack_navi(int navi);
/* ... as `hack` has him, whatever plays */
const RomHackNavi *rom_hack_navi_of(const RomHack *hack, int navi);
/* Whether chip record `id` is the hack's own as its parts play (RomHack.chips, or its .attacks alone without its Chips) */
bool rom_hack_chip(int id);
/* Whose name, row in the list and face Cross `cross` (1-10) wears, which go
 * with the hack's Sprites, by the form it becomes, whoever's moves that has:
 * the hack's own (`row` 0-4 of its list), its other version's where its file
 * is there, else the cartridge's (`row` 0-9, Falzar's after Gregar's) */
typedef enum { LOOK_CARTRIDGE, LOOK_HACK, LOOK_TWIN } RomLookOf;
typedef struct { RomLookOf of; int row; const char *name; uint32_t tint; } RomCrossLook;
RomCrossLook rom_cross_look(int cross);
/* ... its name alone, NULL with no hack or none of either part of it */
const char *rom_cross_name(int cross);

/* BN6_BATTLE_FORM's number and the Cross it is, alone or in Beast Out
 * (BN6_FORM_CROSS_BEAST on): the same on the cartridge, where Cross i is
 * form i; a hack's as its list and its Beast Out commit them. The rest as they came. */
int rom_cross_of_form(int form);
int rom_form_of_cross(int cross);
/* The Cross of Fire chips: HeatCross, or a hack's Fire one */
int rom_fire_cross(void);
const char *rom_fire_cross_name(void);

#endif
