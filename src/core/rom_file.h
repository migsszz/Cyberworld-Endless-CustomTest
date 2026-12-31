/* A ROM's file: a .gba or .nds as it is, or a .zip holding one (stored or deflated,
 * the first .gba or .nds among its members), read the same way by the game's every
 * way to a ROM (docs/engine/zipped-roms.md). */
#ifndef ROM_FILE_H
#define ROM_FILE_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/* What rom_file_head says of a file that holds no ROM to read. */
enum {
	ROM_FILE_BAD = -1,    /* not opened, or a zip it cannot read (encrypted, zip64, another method) */
	ROM_FILE_NONE = -2,   /* a zip with no .gba or .nds in it */
	ROM_FILE_NO_BASE = -3,   /* a hack's patch without the cartridge it changes (rom_patch.h) */
	ROM_FILE_UNKNOWN = -4,   /* a patch this build does not know */
};

/* A file name a ROM may be in: .gba, .nds or .zip, or a hack's .ips where
 * the build knows one, which reads as the patched ROM (rom_patch.h). */
bool rom_file_ours(const char *name);
/* A .zip by its name. */
bool rom_file_zipped(const char *name);
/* The ROM's size in the file (a zip's member unpacked), its first n bytes
 * into head (fewer where the ROM is smaller), or ROM_FILE_*. A zip's member
 * is unpacked only as far as head. */
long rom_file_head(const char *path, uint8_t *head, size_t n);
/* The ROM's first n bytes into out; false where fewer came. */
bool rom_file_read(const char *path, uint8_t *out, size_t n);

/* The file `name` (its whole path in the zip) of the .zip at `path`, unpacked
 * into memory the caller frees, its bytes in *n; NULL where the zip has none
 * by that name, or it is past `most` bytes. */
uint8_t *rom_file_member(const char *path, const char *name, size_t most, size_t *n);

/* Read n bytes in chunks of ROM_FILE_CHUNK, with a shorter last chunk if
 * needed. The receiver consumes each chunk before the next overwrites it.
 * `wanted` names the chunks to read, a byte each, NULL all of them. One
 * that is not comes as NULL (a loose file's is passed over unread). */
#define ROM_FILE_CHUNK 32768u
typedef void (*RomChunk)(void *ctx, const uint8_t *data, size_t n);
bool rom_file_chunks(const char *path, size_t n, const uint8_t *wanted, RomChunk receive, void *ctx);

#endif
