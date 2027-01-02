/* Options' state, shared by its flow (options.c) and its picture
 * (options_draw.c, options_scene.c): the page shown, its lines and the
 * cursor on them, and the question putting a page's lines back. */
#ifndef CW_OPTIONS_STATE_H
#define CW_OPTIONS_STATE_H

#include <SDL.h>
#include <stdbool.h>

#include "navi_log.h"
#include "setting_box.h"
#include "shortcuts.h"

/* A line's kind: the Display page's (Fullscreen, Scale, Smooth motion, and
 * the GBA's screen's Colour correction, Frame blending, LCD 3x and 2nd screen filter, depth,
 * Battle tilt, Chip select and Jack-in, where available: display.h), the Audio page's (Music and Effects,
 * sound_heard.h; Output and Sound, sound_filter.h; BN5 music where its GBA
 * version is there too, bn5_gba.h; Vibration and Trigger effects where the
 * system has them, feel_out.h) and the Game page's (the update found, on the
 * title: update.h; Controls, Shortcuts, Touch controls where a touch screen is
 * (touch.h), Fast forward, Run (field_buttons.h), A's reach (field_buttons.h), Statistics, Updates where the build looks
 * for them, Discord on the desktops (discord.h), and in a run Return to
 * title, last: game.h's emu_to_title); LINE_ADDON to LINE_ADDON_LAST (Crosses), the Add-ons page's, in
 * rom_hack_parts.h's order, and LINE_PATCHES, what was found and its folder's chooser; LINE_CROSS_FILES and LINE_CROSS_WHO on, the Mods page's, the player's characters' folder and each found, and LINE_ROLE to LINE_ROLE_LAST one's own page's, what it is (cross_choice.h's CrossRole); LINE_ASSIST and on, the Accessibility
 * page's, one for each of assist.h's Assist */
#define CROSSES_SHOWN 64   /* the most of the player's characters listed */
enum { LINE_CONTROLS, LINE_SHORTCUTS, LINE_STATS, LINE_UPDATE, LINE_FULLSCREEN, LINE_SCALE, LINE_SMOOTH, LINE_SOUND, LINE_MUSIC, LINE_EFFECTS, LINE_FAST,
	LINE_VIBRATION, LINE_TRIGGERS, LINE_COLOUR, LINE_BLEND, LINE_LCD3X, LINE_SECOND, LINE_OUTPUT, LINE_VOXEL, LINE_TILT, LINE_CHIPS, LINE_JACK, LINE_UPDATES, LINE_DISCORD, LINE_TOUCH, LINE_RUN, LINE_REACH, LINE_BN5_MUSIC, LINE_OP_HUD, LINE_TITLE, LINE_SAVES, LINE_ROMS, LINE_ADDONS, LINE_MODS,
	LINE_ADDON, LINE_ADDON_SPRITES, LINE_ADDON_SOUNDS, LINE_ADDON_MUSIC, LINE_ADDON_UI, LINE_ADDON_ENEMIES, LINE_ADDON_CHIPS, LINE_ADDON_LAST, LINE_PATCHES, LINE_ROLE, LINE_ROLE_LAST = LINE_ROLE + 3, LINE_CROSS_FILES, LINE_CROSS_WHO, LINE_CROSS_LAST = LINE_CROSS_WHO + CROSSES_SHOWN - 1, LINE_ASSIST };
#define LINES_MAX (12 + CROSSES_SHOWN)

/* A line whose value Left, Right, A or a tap turns, and keeps at once */
static inline bool options_line_turns(int kind) { return (kind >= LINE_FULLSCREEN && kind <= LINE_OP_HUD) || (kind >= LINE_ADDON && kind <= LINE_ADDON_LAST) || (kind >= LINE_ROLE && kind <= LINE_ROLE_LAST) || kind >= LINE_ASSIST; }
/* ... one of the Mods page's, or of a character's own there */
static inline bool options_line_crosses(int kind) { return kind >= LINE_ROLE && kind <= LINE_CROSS_LAST; }
/* Discord's presence on (discord.h's, options.c's to ask: the drawing's) */
bool options_discord_on(void);
/* (options_bn5.c) Whether BN5 music has a line, and is the GBA version's */
bool options_bn5_here(void);
bool options_bn5_gba(void);
/* (options_assist.c) The Accessibility page's lines, how many; and one of
 * them, by its kind: its value turned (`dir` -1 or on) and kept, its name,
 * its value's, the note on it, its word in a state, and whether it rests
 * where the game is now (assist.h); and all of them back as they came */
int options_assist_lines(int *kinds);
void options_assist_turn(int kind, int dir);
const char *options_assist_name(int kind);
const char *options_assist_value(int kind);
const char *options_assist_note(int kind);
const char *options_assist_word(int kind);
bool options_assist_rests(int kind);
/* ... the label of the box its note stands in: whose game it changes */
const char *options_assist_label(int kind);
void options_assist_defaults(void);
/* ... and whether a line is Colour filter's or its strength's, which show
 * the colours they move beside the note (options_colours.h) */
bool options_assist_colours(int kind);

/* (options_addons.c) The Add-ons page: whether this build has it, its folder
 * looked through as it opens, the add-on's name, its lines and how many; and
 * one of them, by its kind: turned (false where it cannot be) and kept,
 * whether it is on, its value where that is a name (NULL: On or Off), rests, its box's label, its note and its word in a state;
 * and whether START puts its parts back, and them all back on */
bool options_addons_here(void);
void options_addons_look(void);
const char *options_addons_title(void);
int options_addons_lines(int *kinds);
bool options_addons_turn(int kind, int dir);
bool options_addons_on(int kind);
const char *options_addons_value(int kind);
bool options_addons_rests(int kind);
const char *options_addons_label(int kind);
const char *options_addons_note(int kind);
const char *options_addons_word(int kind);
/* ... Patches pressed, and its chooser each frame: true while it is open */
bool options_addons_choose(void);
bool options_addons_choosing(void);
bool options_addons_resets(void);
void options_addons_defaults(void);

/* (options_cross.c) The Mods page, in two tabs: the player's own characters, and the encounters made for OpenNetBattle;
 * each off, or what is on of its own page, the same way, there in a build that knows no hack
 * too: its lines always have a value of their own, and nothing is START's */
bool options_cross_here(void);
void options_cross_look(void);
const char *options_cross_title(void);
int options_cross_lines(int *kinds);
int options_role_lines(int *kinds);
/* ... its tabs: which is shown, their names, and the other one turned to */
#define OPTIONS_CROSS_TABS 2
int options_cross_tab(void);
const char *const *options_cross_tabs(void);
void options_cross_turn_tab(void);
/* The character of line `kind` the one its own page is about */
void options_cross_open(int kind);
bool options_cross_turn(int kind);
const char *options_cross_name(int kind);
const char *options_cross_value(int kind);
const char *options_cross_label(int kind);
const char *options_cross_note(int kind);
const char *options_cross_word(int kind);
/* ... Files pressed, and its chooser each frame: true while it is open */
bool options_cross_choose(void);
bool options_cross_choosing(void);

/* The pages, L and R turning from one to the next as the Library turns
 * its own (Valhalla's tabs, docs/engine/settings-screens.md). Game stays the
 * last, one L from the first: its Controls and Return to title are what a
 * player opens Options for in a run */
enum { PAGE_DISPLAY, PAGE_AUDIO, PAGE_ACCESS, PAGE_GAME, PAGE_COUNT,
	PAGE_ADDONS = PAGE_COUNT, PAGE_MODS, PAGE_MOD, PAGE_ALL };   /* (no tab of the row: opened from Game's own lines, PAGE_MOD from a line of PAGE_MODS, and B leads back there) */

/* The rows the list shows at once, a page's others scrolled to */
#define OPTIONS_ROWS 3

typedef struct {
	bool open;
	int page;            /* (PAGE_*) */
	int at[PAGE_ALL];  /* the cursor: a line's place in options_lines' list, a page each */
	int top;             /* the list's first row shown */
	int t;               /* frames since it or its page opened (its fade) */
	bool asking;         /* START's question: the page's lines back as they came? */
	bool leaving;        /* ... or Return to title's: the run left for the title? */
	bool yes;            /* ... its cursor on Yes */
	SDL_FingerID finger; /* (a finger that went down on it: only its lift taps) */
	bool finger_down;
} OptionsState;
extern OptionsState O;

/* The page's lines shown, top to bottom: their kinds, and how many */
int options_lines(int kinds[LINES_MAX]);
/* ... the line under the cursor's kind */
int options_line_kind(void);
/* Whether START puts the page's lines back (some line there has a default) */
bool options_page_resets(void);
/* Where a tap at canvas pixel (x, y) from the picture's corner lands: a
 * row's place in the list (0 up), or one of these (TAP_PAGE - p: page p's
 * tab) */
enum { TAP_NONE = -1, TAP_PREV = -2, TAP_NEXT = -3, TAP_DEFAULT = -4, TAP_YES = -5, TAP_NO = -6, TAP_PAGE = -7 };
int options_tap(int x, int y);
/* Options' own picture: a question of its, else the screen over it, else it */
void options_own_draw(void);

#endif
