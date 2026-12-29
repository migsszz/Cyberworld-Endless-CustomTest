/* Options' Accessibility page (docs/game/accessibility.md): what a player
 * may set to play the run their own way. Each line of the page has a few
 * choices, the first the game as designed, and all stand on it as they
 * come. A choice counts from the next frame on, in the middle of a run too.
 *
 * The lines before ASSIST_COLOURS change how the single player game plays.
 * They rest, as if set to their first, in the week's net and in the Net
 * Square, where everyone plays the same (assist_rest). The rest change only
 * the picture, everywhere.
 *
 * This file holds the choices and their words in settings.ini. The page is
 * options_assist.c's, what each does in a run src/director/assist_run.c's,
 * and the picture's src/gfx/colour_filter.c's, src/gfx/flash_soft.c's and
 * src/emu/shake_off.c's. */
#ifndef CW_ASSIST_H
#define CW_ASSIST_H

#include <stdbool.h>

/* The lines, in the page's order */
typedef enum {
	ASSIST_TAKEN,     /* the HP a hit costs MegaMan */
	ASSIST_DEALT,     /* ... and an enemy */
	ASSIST_HP,        /* MegaMan's HP after a battle */
	ASSIST_DEFEAT,    /* where a deletion leads */
	ASSIST_PRICES,    /* the healing SubChips' prices, act by act */
	ASSIST_RANDOM,    /* how many of BN6's random battles come */
	ASSIST_SPEED,     /* a fight's pace */
	ASSIST_COLOURS,   /* the picture's colours, moved apart for an eye that takes them for one */
	ASSIST_STRENGTH,  /* ... by how much */
	ASSIST_FLASHES,   /* the picture's bright flashes */
	ASSIST_SHAKING,   /* the picture's shaking */
	ASSIST_COUNT
} Assist;
/* Whether `a` changes how a run plays */
static inline bool assist_plays(Assist a) { return a < ASSIST_COLOURS; }

/* Choices with a name of their own (the first of each, 0, is the game's) */
enum { ASSIST_HP_FULL = 1 };
enum { ASSIST_DEFEAT_SAVE = 1 };
enum { ASSIST_PRICES_FLAT = 1 };
enum { ASSIST_RANDOM_HALF = 1, ASSIST_RANDOM_NONE = 2 };
enum { ASSIST_COLOURS_PROTAN = 1, ASSIST_COLOURS_DEUTAN, ASSIST_COLOURS_TRITAN };

/* The choice a line stands on, and another taken (the caller keeps it) */
int assist_choice(Assist a);
void assist_set(Assist a, int choice);
/* How many it has */
int assist_choices(Assist a);

/* The choice in effect now: the line's, 0 while it rests */
int assist_now(Assist a);
/* ... as the share of the game's own, in percent (ASSIST_TAKEN, _DEALT and
 * _SPEED), or of the filter's whole (_STRENGTH) */
int assist_percent(Assist a);
/* The picture held still, and its flashes soft: asked by whatever shakes or
 * whitens it */
static inline bool assist_still(void) { return assist_now(ASSIST_SHAKING) != 0; }
static inline bool assist_soft(void) { return assist_now(ASSIST_FLASHES) != 0; }
/* Whether any line changes how the game plays now: the run is named for it
 * (run.h's HELP_ASSIST) */
bool assist_helps(void);

/* Where the lines that change play rest, each told by the part that knows:
 * the week's net (its slot in use, save.c) and the Net Square (while it
 * stands, online_square.c) */
typedef enum { ASSIST_REST_WEEK, ASSIST_REST_SQUARE } AssistRest;
void assist_rest(AssistRest where, bool on);
bool assist_rests(void);

/* A line's key in settings.ini, a choice's word there, and back (0, the
 * game's own, for a word it does not know); assist_read_line takes a line
 * of the file, false for another part's key */
const char *assist_key(Assist a);
const char *assist_word(Assist a, int choice);
bool assist_read_line(const char *key, const char *word);

#endif
