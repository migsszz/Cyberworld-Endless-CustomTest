/* The JACK-IN SETUP's words (title_setup_text.c): its rows, their values,
 * the information on the row under the cursor and what is still shut, in
 * the plain style of the game's menus (docs/voice/rules.md), apart from the
 * logic that says when. The folders', helpers' and threat rungs' own
 * names and lines are meta.c's, the Crosses' powers_words.c's. */
#ifndef CW_TITLE_SETUP_TEXT_H
#define CW_TITLE_SETUP_TEXT_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

typedef enum {
	SW_TITLE,          /* the band's name */
	SW_START_HINT,     /* ... and START's word on it */
	SW_TAB_RUN, SW_TAB_HELP, SW_TAB_EXTRAS,     /* the pages' tabs */
	SW_NET, SW_FOLDER, SW_POWER, SW_THREAT, SW_PARTNER,     /* the RUN page's rows */
	SW_FORM, SW_POWER_NOTE,
	SW_SHORT, SW_ENDLESS, SW_NONE, SW_ON, SW_OFF,      /* their values */
	SW_NEXT,           /* a page's foot */
	SW_JACK_IN,        /* ... the last's */
	SW_INFORMATION,    /* the information box's label, KeyItem's */
	SW_NEW,            /* what the last run opened, as BN6 marks a new mail */
	SW_SHORT_NOTE, SW_SHORT_WIN_NOTE, SW_ENDLESS_NOTE,
	SW_THREAT0_NOTE, SW_THREAT0_WIN_NOTE,
	SW_CROSS_NONE_NOTE, SW_CROSS_CHOSEN_NOTE,
	SW_CROSS_MORE,
	SW_KEEP_NOTE, SW_NEXT_HELP_NOTE, SW_NEXT_EXTRAS_NOTE, SW_GO_NOTE,
	SW_FORM_CROSS_NOTE, SW_FORM_BN5_NOTE, SW_FORM_BN4_NOTE, SW_FORM_MORE, SW_FORM_BN5_START_NOTE, SW_FORM_BN4_START_NOTE,
	SW_START_REST_NOTE, SW_SOUL_NONE_NOTE,
	SW_SOULT, SW_SOULT_NOTE,   /* the BeastOut helper's name and note in a Soul form: SoulT+1's turn */
	SW_LOCKED,         /* a folder of the shelf not yet open: its tag on the FOLDER row (issue #864) */
	SW_SEED, SW_RANDOM,   /* the SEED row and its value untyped (issue #915) */
	SW_SEED_RANDOM_NOTE, SW_SEED_NOTE, SW_SEED_QUIET,   /* ... its notes, Random's and a typed seed's (what a race needs alike, that it counts for nothing) */
	SW_SEED_EDIT_NOTE, SW_SEED_UNDO,   /* ... while its digits are typed */
	SW_NAVI, SW_MEGAMAN, SW_MEGAMAN_NOTE, SW_CHARACTER_NOTE, SW_PROGRAMS, SW_PROGRAMS_NOTE, SW_NAVI_FORM_NOTE, SW_FULL, SW_FULL_NOTE,   /* the NAVI row with a character of the player's own (custom_hero.h): MegaMan, and what the other keeps of him */
	SW_NAVIS, SW_MOVES, SW_BUILT, SW_TAB_BASE, SW_TAB_MODS, SW_CHARGED, SW_BUSTER, SW_AND_CHIPS,   /* NAVI SELECT (title_navi.h): its band, its other two's (title_moves.h, title_built.h), his charged attack's label, MegaMan's, and that chips charge too */
	SW_LIBERATION, SW_LIBERATION_NOTE,   /* the NET row's Liberation mode (lib_mode.h) */
	SW_COUNT
} SetupWord;
const char *setup_word(SetupWord w);
const char *setup_partner_note(char *buf, size_t n, int ai, int editing);

/* The Cross row's note for a Cross with its `strong` power and `weak`
 * element (strong NULL: only the weakness), into buf: '|' breaks a line */
const char *setup_cross_note(char *buf, size_t n, const char *strong, const char *weak);
/* a character's note, his charged attack (BN6's own words for a Cross's) before it, and in its place where chips held charge for him */
const char *setup_character_note(char *buf, size_t n, const char *strong, const char *held);
/* ... and one of the games' own Navis': what he charges, and the element that hits him twice as hard (NULL none) */
const char *setup_navi_note(char *buf, size_t n, const char *charged, const char *weak);
/* a helper's note: what it does, and what else, `more` (NULL: nothing) */
/* a form's record, its best threat rung won (-1 none) */
const char *setup_form_best(char *buf, size_t n, int rung);
const char *setup_helper_note(char *buf, size_t n, const char *about, const char *more);
/* The FOLDER row's count, the folders open of `all` ("3/6"); a
 * locked folder's line under its note, the kind of deed from its `hint`;
 * and once heard, the deed itself from its `opens` (issue #864) */
const char *setup_folder_count(char *buf, size_t n, int open, int all);
const char *setup_folder_hint(char *buf, size_t n, const char *hint);
const char *setup_folder_heard(char *buf, size_t n, const char *opens);
/* A seed as the SEED row and the summary write it, eight hex digits
 * ("00C0FFEE"), into buf (9 bytes at least) */
const char *setup_seed_code(char *buf, size_t n, uint32_t seed);
/* a row's name at (x, y), a count after it in the PET's small capitals where `count` ("3/6", the folders open), NEW after them
 * where `fresh`: orange capitals over their dark red, as BN6 marks a new mail */
void setup_label_draw(int x, int y, const char *s, bool fresh, const char *count);

#endif
