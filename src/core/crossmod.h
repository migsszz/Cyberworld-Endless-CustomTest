/* A custom Cross (docs/game/meta/custom-crosses.md): a player character made
 * for the Hub OS, read from the player's own .zip or folder of it and put
 * together in memory as MegaMan's look in a Cross. Its pictures and its
 * name are the mod's; what the Cross does is this game's: a mod's own
 * script is never run, its words alone say which of BN6's attacks is its
 * (CrossmodCharged). The file is only read. */
#ifndef CW_CROSSMOD_H
#define CW_CROSSMOD_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define CROSSMOD_NAME 12        /* a name's letters at most, */
#define CROSSMOD_ROW_NAME 5     /* ... and those CROSSSELECT's row has room for */

/* What it fights as: a sword where the mod has a saber or sword of its own
 * drawn; else a buster */
typedef enum { CROSSMOD_BUSTER, CROSSMOD_SWORD } CrossmodKind;
/* Its charged attack, BN6's own of it (crossmod_moves.c): a buster's
 * MegaMan's shot where its script names none known, a sword's SlashCross's
 * wide slash, Bass's Shooting Buster or Hell's Rolling, BN4's Bubbler, or
 * BN6's ground wave with poison in it */
typedef enum { CROSSMOD_SHOT, CROSSMOD_SLASH, CROSSMOD_SHOOTING, CROSSMOD_ROLLING, CROSSMOD_BUBBLER, CROSSMOD_WAVE } CrossmodCharged;
/* ... and what a chip held charges: a Null one a cannon's burst and a
 * sword's two swings, or a Null one Hell's Rolling */
typedef enum { CROSSMOD_HELD_NONE, CROSSMOD_HELD_CHIPS, CROSSMOD_HELD_ROLLING } CrossmodHeld;

/* A picture of a state: where it is in the sheet, the point in it that
 * stands on the panel, how long it shows, in frames of the game, and where
 * in it his buster goes (`armed`), a picture of its own, or the blade he
 * swings begins (`blade`); `worn` the number
 * past one of the picture worn over it, a cape's, 0 none; (hx, hy) his
 * sword's hilt, and `arm` the same of a picture that is his arm there
 * (crossmod_onb.h's), 0 his buster's */
typedef struct { int16_t x, y, w, h, ox, oy; uint16_t time; bool flip, armed, hilt, blade; int16_t bx, by, ex, ey, hx, hy; uint16_t worn, arm; } CrossmodFrame;
#define CROSSMOD_STATES 96
#define CROSSMOD_FRAMES 400
typedef struct { char name[32]; uint16_t first, n; } CrossmodState;

typedef struct {
	char name[CROSSMOD_NAME + 1];
	CrossmodKind kind;
	CrossmodCharged charged;
	uint8_t rate;              /* a MegaMan's shot's damage an Attack, 0 as BN6's (10) */
	CrossmodHeld chips;
	uint8_t *sheet;            /* its battle pictures in their colours, 4 bytes a pixel */
	int w, h;
	uint8_t *mug, *emotions;   /* its portrait, and its emotion window's pictures (NULL: none) */
	int mug_w, mug_h, emotions_w, emotions_h;
	bool emotions_count;       /* ... with a number in it: it has them by one alone */
	CrossmodState states[CROSSMOD_STATES];
	int nstates;
	CrossmodFrame frames[CROSSMOD_FRAMES];
	int nframes;
} Crossmod;

/* Whether the .zip or folder at `path` is such a character, by its package */
bool crossmod_there(const char *path);
/* It read; NULL where it is none or its pictures cannot be read. */
Crossmod *crossmod_read(const char *path);
void crossmod_free(Crossmod *m);
/* The state named (its "CHARACTER_" or "PLAYER_" left out), NULL none */
const CrossmodState *crossmod_state(const Crossmod *m, const char *name);
/* The buster (state "BUSTER") over picture `f` of his, NULL for one that is whole */
const CrossmodFrame *crossmod_arm(const Crossmod *m, const CrossmodFrame *f);

/* What is worn over picture `f` (his cape), NULL none */
const CrossmodFrame *crossmod_worn(const Crossmod *m, const CrossmodFrame *f);

/* Where BN6 is to put what it draws on him, in pixels past where MegaMan
 * has it, 0 as his: a chip's icon higher, over his head; a gun on his arm,
 * and a blade in his hand, by the mod's own points */
typedef struct { int8_t head, arm, blade_x, blade; } CrossmodReach;
CrossmodReach crossmod_reach(const Crossmod *m);

/* What else of his stands in for MegaMan's as a character of the run's
 * (docs/game/meta/custom-crosses.md), each a sheet and its states alone:
 * his walk on the net, his portrait's faces, his emotion window's. NULL
 * where the mod has none. */
typedef enum { CROSSMOD_WALK, CROSSMOD_TALK, CROSSMOD_MOODS } CrossmodPart;
Crossmod *crossmod_part(const char *path, CrossmodPart part);

/* Its `charged`, `rate` and `chips`, by its kind and its script (NULL none) */
void crossmod_moves(Crossmod *m, const char *lua);

/* MegaMan's battle animations as a sprite of BN6's, from the mod's: each as
 * many pictures as `base`, MegaMan's own sprite, has in it, for as long, so
 * that BN6's code finds what it waits for; then, a sword's, its slash
 * (`slash` its number, -1 none), played for CROSSMOD_SLASH_FOR. False
 * without memory, or where it passes `most` bytes. */
#define CROSSMOD_SLASH_FOR 12
typedef struct { uint8_t *data; size_t size; int slash; int tiles; } CrossmodSprite;
bool crossmod_sprite(const Crossmod *m, const uint8_t *base, size_t base_size, size_t most, CrossmodSprite *out);

/* His sprite's palettes: MegaMan's first five (BN6_LOOK_PAL_*), then one
 * for each of the ten Crosses, his own until crossmod_tint's is written
 * over it: his colours `pal`, each on `pixels` of his,
 * what he wears turned to `rgb` (0xRRGGBB) */
#define CROSSMOD_TINTS_FROM 5
#define CROSSMOD_TINTS 10
void crossmod_tint(const uint16_t pal[16], const uint32_t pixels[16], uint32_t rgb, uint16_t out[16]);
/* ... where the first is in the sprite's bytes */
size_t crossmod_palettes(const CrossmodSprite *s);

/* MegaMan on the net's field the same way, his own number of animations
 * (crossmod_field.c), from a mod's CROSSMOD_WALK; and his portrait in a
 * chat box, its eyes and mouth as BN6 moves them, from its CROSSMOD_TALK */
bool crossmod_field(const Crossmod *walk, const uint8_t *base, size_t base_size, size_t most, CrossmodSprite *out);
bool crossmod_mug(const Crossmod *talk, size_t most, CrossmodSprite *out);

/* A window of a picture (`w` pixels a row, 4 bytes each) from (x, y), `cw` x
 * `ch`, in `inks` colours at most (15): 0 where it is clear, else 1 on, into
 * `out`, a byte a pixel, and the colours into `pal` */
void crossmod_window(const uint8_t *rgba, int w, int h, int x, int y, int cw, int ch, int inks, uint8_t *out, uint16_t pal[16]);

/* His emotion window as BN6 draws one (crossmod_face.c): the face's tiles,
 * four across and two down, then those of its right end, two and two, and
 * its palette. False where the mod has none of a window's size. */
#define CROSSMOD_FACE_BYTES 0x180
bool crossmod_face(const Crossmod *m, uint8_t tiles[CROSSMOD_FACE_BYTES], uint8_t pal[0x20]);
/* ... one of his CROSSMOD_MOODS, by its state (one with a number after it does) */
bool crossmod_mood(const Crossmod *moods, const char *state, uint8_t tiles[CROSSMOD_FACE_BYTES], uint8_t pal[0x20]);

/* ---- the player's files of them (crossmod_find.c) ---- */

/* Each such character in `dir` (the ROMs' folder) or in a folder of it, by
 * its .zip or folder: `take` until it says true; what it said */
bool crossmod_each(const char *dir, bool (*take)(const char *path, void *user), void *user);
/* The one whose file or folder is named `file`; false none */
bool crossmod_find(const char *dir, const char *file, char *path, size_t n);
/* Its name alone, by its package, "" none */
void crossmod_name_of(const char *path, char *name, size_t n);

#endif
