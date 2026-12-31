/* A hack of BN6 as its patch: an .ips beside an unmodified Cybeast Gregar
 * (USA) reads as the hack's ROM, put together in memory
 * (docs/rom/rom-hacks.md, As a patch). rom_file.c asks here for an .ips, so
 * every way to a ROM takes one. Neither file is ever written. */
#ifndef CW_ROM_PATCH_H
#define CW_ROM_PATCH_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "rom_hack.h"

/* An .ips by its name, in a build that knows a hack */
bool rom_patch_name(const char *name);
/* The hack the file at `path` is the patch of, by its first bytes and its
 * size; NULL for any other */
const RomHack *rom_patch_of(const char *path);
/* rom_file_head and rom_file_read for an .ips: ROM_FILE_UNKNOWN where it is
 * no known hack's, ROM_FILE_NO_BASE where the cartridge it changes is neither
 * beside it or in the folder over it, nor in, nor beside the hack that is in */
long rom_patch_head(const char *path, uint8_t *head, size_t n);
bool rom_patch_read(const char *path, uint8_t *out, size_t n);
/* The hack the BN6 file at `path`, `head` its header and `size` its bytes
 * as rom_file_head gave them, is or is the patch of; NULL for a cartridge */
const RomHack *rom_patch_hack(const char *path, const uint8_t *head, long size);
/* The cartridge `hack` changes, whole and unmodified, into `out`'s
 * GBA_ROM_SIZE bytes: the one that is in, else the one beside
 * `path`, else the one beside the hack that is in */
bool rom_patch_cartridge(const char *path, const RomHack *hack, uint8_t *out);
/* The ROM folder the file at `path` belongs to, ending in its slash: its own,
 * or, for a patch in a folder of patches, the one over it with the cartridge */
void rom_patch_home(const char *path, char *dir, size_t n);
/* `take` on each known patch in the folders directly in `dir`, a player's
 * "Patches" among the ROMs, until one is taken */
bool rom_patch_each(const char *dir, bool (*take)(const char *path, void *user), void *user);
/* A BN6 that is not the one chosen (rom.h's rom_prefer; only a build that knows a hack asks) */
bool rom_second_choice(const char *path);
/* rom_patch_each's for a start: the patch chosen read, any other's path kept in `user`'s 1024 bytes as passed over */
bool rom_patch_found(const char *path, void *user);
/* The cartridge that is in, `data` its GBA_ROM_SIZE bytes, for a patch in
 * another folder; NULL where what is in is not Gregar (USA) as it came */
void rom_patch_base(const uint8_t *data);

#endif
