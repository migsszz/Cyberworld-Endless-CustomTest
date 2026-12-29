/* The player's devices as the settings show them, on the controls screen
 * (controls.h) and the Shortcuts one (shortcuts.h): the two tabs,
 * Controller and Keyboard, the pad used last by its name, and a button or
 * key as its sign and its word. */
#ifndef CW_DEVICE_SHOWN_H
#define CW_DEVICE_SHOWN_H

#include <stdbool.h>

/* (desktops and browsers have a keyboard to set as well) */
#if defined(CW_DESKTOP) || defined(__EMSCRIPTEN__)
#define KEYS 1
#else
#define KEYS 0
#endif

enum { TAB_PAD, TAB_KEYS };

/* The pad a screen speaks of: the one used last, or none there and an
 * Xbox pad's places in a handheld's words */
typedef struct {
	bool there;
	int family, style;            /* (padmap.h's) */
	char name[40];
} PadShown;
void device_pad(PadShown *pad);
/* The tab a screen opens on: the keyboard's where a key was the last
 * thing used, or no pad is there */
int device_tab_first(const PadShown *pad);

/* The tabs on the body under the band, the open one dark as the band,
 * and `note` in small letters at their right, cut to its room; where a tap
 * at canvas pixel (x, y) from the picture's corner lands (-1 for none) */
#define DEVICE_TABS_Y 18
void device_tabs_draw(int x0, int y0, int tab, const char *note, bool faint);
int device_tab_at(int x, int y);

/* A key's word, short where its name is long ("Enter", "Bksp", "KP 8") */
const char *device_key_word(int scancode);
/* `words`, a button's or a key's, `w` wide at most: its sign where it has
 * one (controls_glyph.h), the word too where it is longer than the sign's */
void device_input_draw(int x, int y, int style, const char *words, int w, bool focus);

#endif
