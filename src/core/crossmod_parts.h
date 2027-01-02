/* What crossmod.c reads a mod's files with, for what is not a player's
 * character (crossmod_foe.c). */
#ifndef CW_CROSSMOD_PARTS_H
#define CW_CROSSMOD_PARTS_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "crossmod.h"

#define TEXT_MOST (1u << 20)   /* a text of a mod's at most */

/* The file `name` of the mod at `path`, a NUL past its end; a picture of it, 4 bytes a pixel: NULL none, the caller's to free */
uint8_t *mod_file(const char *path, const char *name, size_t most, size_t *n);
uint8_t *mod_picture(const char *path, const char *name, int *w, int *h);
/* An animation's text read into `m`, past the states it has */
void mod_animation(Crossmod *m, const char *text);
/* The pictures of `o` after his, its sheet under his own: the first's number, -1 with no room */
int mod_joined(Crossmod *m, const Crossmod *o);
/* Whether the line `p` is in is the script's, and not a comment; the file in quotes at `p`, in its line, whose name ends in `ends` */
bool mod_live(const char *lua, const char *p);
bool mod_file_at(const char *p, const char *ends, char *out, size_t n);

#endif
