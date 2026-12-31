/* A custom Cross's file (core/crossmod.h), chosen on Options' Custom Cross
 * page or dropped on the ROMs screen: kept with the ROMs. */
#ifndef CW_LAUNCHER_CROSS_H
#define CW_LAUNCHER_CROSS_H

#include <stdbool.h>
#include <stddef.h>

/* The .zip at `path` copied into `rom_dir`'s Crosses, its name there in
 * `name`; one of that name and bytes there already is left as it is, and
 * another of that name too, the copy numbered. False where it is no
 * character, or cannot be kept. */
bool cross_file_keep(const char *path, const char *rom_dir, char *name, size_t n);

#endif
