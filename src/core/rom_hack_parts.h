/* Which parts of a hack of BN6 play (Options' Add-ons page, options_addons.c):
 * the hack's ROM with every other part put back as its cartridge has it, in
 * memory, by the cartridge beside it (docs/rom/rom-hacks.md, In parts). */
#ifndef CW_ROM_HACK_PARTS_H
#define CW_ROM_HACK_PARTS_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "rom_hack.h"

/* The parts, in the page's order. Enemies is the movesets, HP and names of
 * its viruses and Navis. Chips is its chips' records, pictures and words, its
 * NaviCust programs and MegaMan's buster, and a save goes with them. Crosses
 * is what each form of MegaMan does, and which are listed; how they look in
 * the list and the emotion window is Sprites. */
typedef enum { HACK_SPRITES, HACK_SOUNDS, HACK_MUSIC, HACK_UI, HACK_ENEMIES, HACK_CHIPS, HACK_CROSSES, HACK_PARTS } HackPart;
#define HACK_CODE (1u << HACK_ENEMIES | 1u << HACK_CHIPS | 1u << HACK_CROSSES)   /* those with code of its own */
#define HACK_ALL ((1u << HACK_PARTS) - 1)

/* The parts the next start takes (a bit each), all until settings.ini says
 * otherwise (startup.c); its key there for one */
unsigned rom_hack_wanted(void);
void rom_hack_want(HackPart part, bool on);
const char *rom_hack_part_key(HackPart part);
/* ... and Enemies and Chips as one, in a settings.ini of before they were two */
#define ROM_HACK_MECHANICS_KEY "addon_mechanics"
/* Whether the next start plays both versions of a hack as one, with all ten
 * Crosses (settings.ini's BN6 is ROM_HACK_UNIFIED), and whether they do now */
#define ROM_HACK_UNIFIED "unified"
bool rom_hack_unified_wanted(void);
void rom_hack_unified_want(bool on);
bool rom_hack_unified(void);

/* `data`, the ROM of `hack`, with every part not in `parts` as `cartridge`
 * (GBA_ROM_SIZE bytes) has it. A character's sprite is the chosen part's only
 * where it has, and draws, the animations the code that plays asks for.
 * False, and `data` as it was, without the memory for it. */
bool rom_hack_mix(uint8_t *data, const uint8_t *cartridge, const RomHack *hack, unsigned parts);

/* Every chip the ROM's own lists give (an enemy's drops, the Chip Order, the
 * traders' prizes, the preset folders) in a code it comes in, by the records
 * `data` has: GiveChips' choice, its first. How many were not */
int rom_hack_codes(uint8_t *data);

/* What a chip's Navi brings with him, an object of his drawn from sprite
 * `number` of the Navis' list, in the last ROM mixed: the one it has instead,
 * in list ROM_HACK_CHIP_LIST, for the Navi whose object is of `type`
 * (BN6_T1_TYPE); -1 as the boss's */
#define ROM_HACK_CHIP_LIST 9
int rom_hack_chip_navi(int type, int number);

/* The hack that is in where this part of it plays, else NULL */
const RomHack *rom_hack_with(HackPart part);
/* ... where any of its code does (HACK_CODE) */
const RomHack *rom_hack_with_code(void);

/* The other version's file beside `path`, where `hack` plays from it with its
 * Crosses or its Sprites: what a unified list takes of its ROM (its Crosses' rows, its
 * Beast Out's button and card), kept in memory; nothing without the file */
void rom_hack_twin_read(const char *path, const RomHack *hack);
bool rom_hack_twin_read_in(void);   /* (whether it was found) */
/* `n` bytes of that ROM at file offset `at`, NULL where none was read or they are none of those kept */
const uint8_t *rom_hack_twin_at(uint32_t at, size_t n);

/* CROSSSELECT's rows (from BN6_CROSS_ART to its last palette) as a ROM drew
 * them, whatever was put back over them: the hack's or, from its cartridge,
 * BN6's; NULL where that one was not read */
#define ROM_HACK_ROWS 0x6E5D50u
#define ROM_HACK_ROWS_SIZE 0x17C0u
void rom_hack_rows_keep(const uint8_t *hack, const uint8_t *cartridge);
const uint8_t *rom_hack_rows(bool cartridge);

/* What the folder of the BN6 that is in, and `rom_dir`, hold: the known hacks (a bit each,
 * rom_hack_at's), a file or a patch, and the cartridge they are made from,
 * without which one plays whole */
typedef struct { unsigned hacks; bool cartridge; } HackFound;
HackFound rom_hack_look(const char *rom_dir);

#endif
