/* What makes a sprite of BN6's from a mod's pictures, shared by his battle
 * one (crossmod_sprite.c) and his field's (crossmod_field.c). */
#ifndef CW_CROSSMOD_MAKE_H
#define CW_CROSSMOD_MAKE_H

#include "crossmod.h"

#define INKS 15
#define COLOURS_MOST 1024
#define PICTURE 20           /* bytes a picture's record */
#define LAST 0x80
/* His palettes, MegaMan's first five: 0 his own, and those BN6 picks for him by itself (BN6_LOOK_PAL_*) */
#define PALETTES 5
#define PALE 1
#define SYNCHRO 4

typedef struct { uint8_t *b; size_t n, room; bool full; } Out;
/* ... `n` bytes after the last, where they went; and up to a word's end */
size_t mk_put(Out *o, const void *data, size_t n);
void mk_align(Out *o);

typedef struct { int r, g, b; long n; int to; } Colour;
typedef struct { Colour c[COLOURS_MOST]; int n; uint16_t ink[INKS + 1]; } Colours;
/* The colours counted cut to `keep`, each one's ink in .to */
void mk_reduce(Colours *cs, int keep);

/* What is being made: the picture each of the mod's frames became (0 not yet), and the one of none */
typedef struct {
	const Crossmod *m;
	Colours cs;
	uint8_t dark;          /* the ink of a shadow put under him, 0 none: then it, or his own, is the first part of each picture */
	int shade;             /* ... the colour of one drawn in his pictures, -1 none, */
	int shade_top, shade_run;   /* ... its first row, from his feet, and the least of it side by side */
	Out out;
	uint32_t tiles[CROSSMOD_FRAMES + 1], parts[CROSSMOD_FRAMES + 1];
	int most;
	int tints;             /* palettes past MegaMan's first, his own (CROSSMOD_TINTS) */
} Making;
void mk_colours(Making *k, const CrossmodState *s);
/* Picture `f` (NULL none) in the sprite, once: where its tiles and its parts are */
bool mk_picture(Making *k, const CrossmodFrame *f, uint32_t *tiles, uint32_t *parts);
/* His palettes and a still picture's steps, where they are */
uint32_t mk_ends(Making *k, uint32_t *step);
/* The picture of `s` that shows `at` of `whole` into its part [from, to) in eighths */
const CrossmodFrame *mk_when(const Crossmod *m, const CrossmodState *s, int from, int to, int at, int whole);
/* An animation of the base's: its pictures' count, 0 where it has none such, and the time before picture `upto` (-1: all of it) */
int mk_base_frames(const uint8_t *base, size_t size, int anim, int upto, int *before, uint8_t rec[PICTURE]);

#endif
