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

/* Its element, by its package */
typedef enum { CROSSMOD_NULL, CROSSMOD_FIRE, CROSSMOD_AQUA, CROSSMOD_ELEC, CROSSMOD_WOOD, CROSSMOD_WIND, CROSSMOD_BREAK } CrossmodElement;

/* What it fights as: a sword where the mod has a saber or sword of its own
 * drawn; else a buster */
typedef enum { CROSSMOD_BUSTER, CROSSMOD_SWORD } CrossmodKind;
/* Its charged attack, BN6's own of it (crossmod_moves.c): a buster's
 * MegaMan's shot where its script names none known, a sword's SlashCross's
 * wide slash, Bass's Shooting Buster or Hell's Rolling, BN4's Bubbler, or
 * BN6's ground wave with poison in it; from CROSSMOD_TORNADO on one of the
 * mod's own pictures and numbers (crossmod_strike.h) */
typedef enum { CROSSMOD_SHOT, CROSSMOD_SLASH, CROSSMOD_SHOOTING, CROSSMOD_ROLLING, CROSSMOD_BUBBLER, CROSSMOD_WAVE,
	CROSSMOD_TORNADO, CROSSMOD_SPARK, CROSSMOD_PLANET, CROSSMOD_PRESS, CROSSMOD_FIST, CROSSMOD_FIRELINE, CROSSMOD_BURNER, CROSSMOD_FIREBALL,
	CROSSMOD_MAGICIAN, CROSSMOD_BIKE, CROSSMOD_SHURIKEN,
	/* (an encounter's: StarMan's, and what any of them goes by) */
	CROSSMOD_STAR_ARROW, CROSSMOD_STAR_FALL, CROSSMOD_MOON_DANCE, CROSSMOD_TWIN_ARROW, CROSSMOD_STAR_SHOWER, CROSSMOD_STAR_LINE, CROSSMOD_TWIN_MOON, CROSSMOD_WARP,
	/* (what a held chip charges or brings with it, and what B and back does: crossmod_chips.h) */
	CROSSMOD_TORNADOS, CROSSMOD_BURNERS, CROSSMOD_TOWER, CROSSMOD_CUBE, CROSSMOD_BOMB, CROSSMOD_HOLY,
	CROSSMOD_GUST, CROSSMOD_GRENADES, CROSSMOD_BURST, CROSSMOD_VINES,
	CROSSMOD_THORN, CROSSMOD_SPIKES } CrossmodCharged;   /* (PlantMan's and Berkana's charged attacks) */
/* ... and what a chip held charges: a Null one a cannon's burst and a
 * sword's two swings, a Null one Hell's Rolling, or a sword's his own
 * saber's slashes (CROSSMOD_MOVE_SABER) and the charged one after them;
 * or chips of one element as his mod has it (`holds`, crossmod_chips.h) */
typedef enum { CROSSMOD_HELD_NONE, CROSSMOD_HELD_CHIPS, CROSSMOD_HELD_ROLLING, CROSSMOD_HELD_COMBO, CROSSMOD_HELD_ELEMENT } CrossmodHeld;
typedef struct { uint8_t row, element, time; } CrossmodHolding;   /* which (past 0), the chips' BN6_CHIP_ELEMENT, and for how many frames */
/* His mod's special, on B and back: BN6's own AntiDmg or Reflect with its damage, or one of the mod's own (`boss[CROSSMOD_ON_LEFT]`) */
typedef enum { CROSSMOD_NO_SPECIAL, CROSSMOD_ANTIDMG, CROSSMOD_REFLECT, CROSSMOD_OWN_SPECIAL } CrossmodSpecial;
enum { CROSSMOD_ON_CHIP = 1, CROSSMOD_ON_LEFT, CROSSMOD_ONS };   /* (a player's character's places in `boss`: what a held chip does, and B and back) */

/* A picture of a state: where it is in the sheet, the point in it that
 * stands on the panel, how long it shows, in frames of the game, and where
 * in it his buster goes (`armed`), a picture of its own, or the blade he
 * swings begins (`blade`); `worn` the number
 * past one of the picture worn over it, a cape's, 0 none; (hx, hy) his
 * sword's hilt, and `arm` the same of a picture that is his arm there
 * (crossmod_onb.h's), 0 his buster's */
typedef struct { int16_t x, y, w, h, ox, oy; uint16_t time; bool flip, armed, hilt, blade; int16_t bx, by, ex, ey, hx, hy; uint16_t worn, arm; } CrossmodFrame;
#define CROSSMOD_STATES 112
#define CROSSMOD_FRAMES 480
typedef struct { char name[32]; uint16_t first, n; } CrossmodState;

/* An encounter's moves (crossmod_foe.c) at most, each a CrossmodCharged: those of its plain version, two more each of the
 * next, and its warp last; and its four ranks, V1 to V3 and SP, as its script has them: HP, a hit's damage and the frames it stands between two moves */
#define CROSSMOD_BOSS 8
#define CROSSMOD_BOSS_PLAIN 3
#define CROSSMOD_BOSS_RATE 20   /* ... and what one does for each Attack */
typedef enum { CROSSMOD_V1, CROSSMOD_V2, CROSSMOD_V3, CROSSMOD_SP, CROSSMOD_RANKS } CrossmodRank;
typedef struct { uint16_t hp, hit, idle; } CrossmodRanked;

typedef struct Crossmod {
	char name[CROSSMOD_NAME + 1];
	uint8_t element;           /* its package's (CrossmodElement) */
	CrossmodKind kind;
	CrossmodCharged charged;
	uint8_t rate;              /* a MegaMan's shot's damage an Attack, 0 as BN6's (10) */
	CrossmodHeld chips;
	CrossmodHolding holds;
	CrossmodSpecial special;
	uint8_t *sheet;            /* its battle pictures in their colours, 4 bytes a pixel */
	int w, h;
	uint8_t *mug, *emotions;   /* its portrait, and its emotion window's pictures (NULL: none) */
	int mug_w, mug_h, emotions_w, emotions_h;
	bool emotions_count;       /* ... with a number in it: it has them by one alone */
	CrossmodState states[CROSSMOD_STATES];
	int nstates;
	CrossmodFrame frames[CROSSMOD_FRAMES];
	int nframes;
	uint8_t boss[CROSSMOD_BOSS];   /* an encounter's moves (a player's character's: CROSSMOD_ON_CHIP), */
	int nboss;                 /* ... 0 a player's character, or one whose moves are not known */
	CrossmodRanked ranks[CROSSMOD_RANKS];
	struct Crossmod *charge;   /* what shows round him as he charges (states "CHARGING" and "CHARGED"), NULL none */
} Crossmod;

/* Whether the .zip or folder at `path` is such a character, by its package */
bool crossmod_there(const char *path);
/* It read; NULL where it is none or its pictures cannot be read. */
Crossmod *crossmod_read(const char *path);
void crossmod_free(Crossmod *m);

/* An encounter made for OpenNetBattle (docs/game/meta/custom-crosses.md, Encounters): a Navi or a virus one fights there, in the
 * file that has the character itself. Whether `path` is one, its name alone, and it read in the colours of `rank`, as a mod of
 * a player's is (its states by MegaMan's names); its script is never run. */
bool crossmod_foe_there(const char *path);
void crossmod_foe_name(const char *path, char *name, size_t n);
Crossmod *crossmod_foe_read(const char *path, CrossmodRank rank);
/* The state named (its "CHARACTER_" or "PLAYER_" left out), NULL none */
const CrossmodState *crossmod_state(const Crossmod *m, const char *name);
/* ... by its whole name first: what leaves him may be called as the state he sends it in is */
const CrossmodState *crossmod_thing(const Crossmod *m, const char *name);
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

/* Its `charged`, `rate`, `chips` and `special`, by its kind and its script (NULL none) */
void crossmod_moves(Crossmod *m, const char *lua);

/* MegaMan's battle animations as a sprite of BN6's, from the mod's: each as
 * many pictures as `base`, MegaMan's own sprite, has in it, for as long, so
 * that BN6's code finds what it waits for; then, a sword's, its slash
 * (`slash` its number, -1 none), played for CROSSMOD_SLASH_FOR. False
 * without memory, or where it passes `most` bytes. */
#define CROSSMOD_SLASH_FOR 12
/* ... and the moves he has of his own past MegaMan's, each his sprite's
 * where the mod draws it whole: his gun for the buster and its charged
 * shot, his saber's three slashes, his shield raised, held, lowered and
 * thrown, his own charged attack (crossmod_strike.h) and how it goes on. `anim` -1 none; in frames how long it is, when it strikes (or
 * lets go, or is down) and from when the next may follow */
enum { CROSSMOD_MOVE_GUN, CROSSMOD_MOVE_GUN_CHARGED, CROSSMOD_MOVE_SABER, CROSSMOD_MOVE_SHIELD = CROSSMOD_MOVE_SABER + 3,
	CROSSMOD_MOVE_SHIELD_HELD, CROSSMOD_MOVE_SHIELD_LOWERED, CROSSMOD_MOVE_SHIELD_THROWN, CROSSMOD_MOVE_STRIKE, CROSSMOD_MOVE_STRIKE_HELD,
	CROSSMOD_MOVE_BOSS, CROSSMOD_MOVES = CROSSMOD_MOVE_BOSS + CROSSMOD_BOSS };   /* (an encounter's, by their place in `boss`) */
typedef struct { int16_t anim; uint8_t time, hit, next; } CrossmodMove;
typedef struct { uint8_t *data; size_t size; int slash; int tiles; CrossmodMove moves[CROSSMOD_MOVES]; } CrossmodSprite;
/* Whether he has all of his shield's, and the shield thrown; and all his saber's slashes */
bool crossmod_shields(const Crossmod *m);
bool crossmod_combo(const Crossmod *m);
/* ... the state of a move of his, NULL where the mod has none such whole */
const CrossmodState *crossmod_move(const Crossmod *m, int move);
bool crossmod_sprite(const Crossmod *m, const uint8_t *base, size_t base_size, size_t most, CrossmodSprite *out);

/* A sprite of BN6's of what is not him: an animation a name of `states`
 * (NULL a clear one), each picture as long as the mod has it, the second's
 * `up` pixels higher and the third's over again for `stays` frames: his shield in the air, and the sparks of `m->charge` */
bool crossmod_effect(const Crossmod *m, const char *const *states, int n, int up, int stays, size_t most, CrossmodSprite *out);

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
/* ... and each encounter */
bool crossmod_foe_each(const char *dir, bool (*take)(const char *path, void *user), void *user);
/* The one whose file or folder is named `file`; false none */
bool crossmod_find(const char *dir, const char *file, char *path, size_t n);
/* Its name alone, by its package, "" none */
void crossmod_name_of(const char *path, char *name, size_t n);

#endif
