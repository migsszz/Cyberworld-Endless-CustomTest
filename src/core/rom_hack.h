/* The ROM hacks of BN6 that can stand in BN6's slot, each by the exact file
 * its patch makes of an unmodified Gregar (docs/rom/rom-hacks.md). A hack
 * keeps BN6's own tables where Gregar has them and its additions past the
 * cartridge's 8 MB, where the engine otherwise keeps its own data, so only
 * a build with the wide layout (CW_BN6_WIDE, free_space.h) knows any. */
#ifndef CW_ROM_HACK_H
#define CW_ROM_HACK_H

#include <stddef.h>

typedef struct RomHack {
	const char *name, *sha1;
	const char *code;     /* the header's game code, its cartridge's own */
	size_t size;          /* the patched file's bytes, more than a cartridge's 8 MB */
	const char *folder;   /* its saves' own folder in the data folder: no run or state of another ROM's fits it */
} RomHack;

/* The one with this game code and size, NULL for none (its SHA-1 still to
 * be checked) */
const RomHack *rom_hack_of(const char code[4], long size);

#endif
