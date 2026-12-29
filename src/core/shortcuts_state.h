/* The Shortcuts screen's state, shared by its flow (shortcuts.c) and its
 * picture (shortcuts_draw.c). */
#ifndef CW_SHORTCUTS_STATE_H
#define CW_SHORTCUTS_STATE_H

#include <stdbool.h>

#include "device_shown.h"

#define SHORTCUT_ROWS 5       /* the rows in view, the rest a scroll away: what an Xbox pad has free */
#define SHORTCUT_BUTTONS 64   /* the most a tab lists: a pad's inputs, or the keys pressed on it */

typedef struct {
	bool open;
	int tab, t;                    /* (TAB_PAD or TAB_KEYS); frames since it opened */
	PadShown pad;
	int n, button[SHORTCUT_BUTTONS];   /* the tab's rows: a pad's inputs (padmap.h) or keys (scancodes) */
	int at, top;                   /* the cursor's row, and the first in view */
	bool asking, yes;              /* START's question: the tab's as they came? */
} ShortcutsState;
extern ShortcutsState S;

/* A row's shortcut (PAD_FAST to PAD_ROWS - 1, KEYS_FAST's the same), -1 none */
int shortcuts_of(int row);
/* ... and its button's words */
const char *shortcuts_word(int row);
/* Where a tap lands: a row's place in the list, or one of these
 * (SHORTCUT_TAB - t: tab t) */
enum { SHORTCUT_NOWHERE = -1, SHORTCUT_DEFAULT = -2, SHORTCUT_YES = -3, SHORTCUT_NO = -4, SHORTCUT_TAB = -5 };
int shortcuts_tap_at(int x, int y);

#endif
