/* A finger on BN6's folder editor where the second screen has its chips
 * (second_folder_touch.c; docs/engine/second-screen.md, The folder by
 * touch). BN6's own keys, pressed for the player: its cursor goes to the
 * chip and A marks it, A on one of the other list then changes the two,
 * as BN6 does it, with its own limits and messages. */
#ifndef CW_FOLDER_TOUCH_H
#define CW_FOLDER_TOUCH_H

#include <stdbool.h>
#include <stdint.h>

#include "folder_editor.h"

typedef enum {
	FOLDER_TAKE,     /* A on line `i`: marks it (a mark on another of its list let go first), changes it for the
	                  * marked one of the other list, or, marked itself, sends it to the other list; where BN6 asks
	                  * for the Regular chip or a TagChip, one of the folder's is the answer */
	FOLDER_LIFT,     /* marks it, whatever was marked let go: a chip the finger carries */
	FOLDER_PUT,      /* the chip lifted changed for this one of the other list */
	FOLDER_SEND,     /* ... or sent to the other list */
	FOLDER_LET_GO,   /* the mark let go; with none, nothing: B would leave the editor */
	FOLDER_PAGE      /* A on the message that stands over the lists */
} FolderDeed;

/* What the finger did, to be done after what it did before. A line of the
 * pack's is found again by its chip, where a change before it moved it */
void folder_touch_do(FolderDeed deed, EditSide side, int i);
/* The line it rests on, for BN6's cursor to go to once nothing is left to
 * do; `i` -1 none */
void folder_touch_look(EditSide side, int i);
/* Whether anything is left to do; and the line it is about, false with
 * none. A message BN6 answers a change with ends it all */
bool folder_touch_busy(void);
bool folder_touch_toward(EditSide *side, int *i);
/* This frame's keys with its own beside them; a key of the player's ends
 * what it was at */
uint32_t folder_touch_keys(uint32_t keys);

#endif
