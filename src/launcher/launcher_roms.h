/* The ROMs as the launcher has them (launcher_roms.c): which cartridge is
 * read, what a file chosen or dropped turns out to be, the copies kept in
 * the ROM folder, the ROM folder looked at again, and the first visit (launcher.ini in the data folder). */
#ifndef CW_LAUNCHER_ROMS_H
#define CW_LAUNCHER_ROMS_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "launcher_text.h"
#include "rom_hack.h"
#include "rom_share.h"

/* Whether cartridge `slot` (launcher_text.h's SLOT_*) is read: BN6's ROM
 * (rom.h's R) or an extra one's (XR) */
bool roms_have(int slot);
/* One selection, drop or automatic scan. Initialise before with the
 * slots already in use. The rest starts empty. */
typedef struct {
	unsigned before, local, already;
	int rejected;
	bool copy_failed;
	char problem[400], near_miss[NEARS][400];
	char beside[1024];
	char gba[1024];      /* BN5's GBA version among the files picked (bn5_gba.h), "" none */
	char second[1024];   /* a BN6 passed over in a folder: not the one chosen (rom.h's rom_prefer), taken where it is alone */
	char swap[1024];     /* a BN6 picked while the other is in, the cartridge or a hack of it (`swap_to`, NULL the cartridge) */
	const RomHack *swap_to;
	char also[3][1024];  /* ... others of the same go, or a picked folder's patches, kept beside it (`also_to`) */
	const RomHack *also_to[3];
	char patch[2][1024]; /* hacks' patches picked without their cartridge, looked at again once the rest is in (`patch_last`) */
	bool patch_last;
	char cross[1024];    /* a custom Cross's file picked (launcher_cross.h) */
	bool music;          /* BN5's music plays from one that came in now */
} RomScan;
void roms_take(const char *path, RomScan *scan);
void roms_reload(const char *rom_dir, bool defaults, RomScan *scan);
/* (phones) Whether the picker that closed just now kept BN5's GBA version
 * in the ROM folder: its music on, or why not */
bool roms_picked_gba(RomScan *scan);
/* The known patches in `dir`, or in the folders there, kept in `rom_dir`
 * beside the BN6 that is in; false where one could not be */
bool roms_patches(const char *dir, const char *rom_dir);
/* Keep new copies once and return the colour and words of the result. */
int roms_result(RomScan *scan, const char *rom_dir, char *out, size_t n);

/* The BN6 that is in and the other one in `rom_dir`, its cartridge or a
 * hack of it: the next start's choice turned over, what plays then in
 * `out`; false where there is no other. Whether this build knows a hack. */
bool roms_turn(const char *rom_dir, char *out, size_t n);
bool roms_hacks(void);

/* A slot's ROM as a file: its size (Double Team DS's is a DS cartridge's) */
size_t roms_file_size(int slot);
/* A ROM another device sent (rom_share.h's ShareKeep, on its thread): kept
 * in `dir` under its game's name where it is exactly a slot's, checked
 * before a byte of it is written */
ShareKept roms_keep_sent(int slot, const uint8_t *data, size_t n, const char *dir);

/* The first complete start shows the verified set. An older launcher.ini
 * also counts as a visit, but can never substitute for a missing file. */
bool roms_visited(void);
void roms_record_write(void);

#endif
