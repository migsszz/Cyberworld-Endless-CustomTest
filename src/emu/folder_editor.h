/* BN6's folder editor as its memory has it (docs/rom/pet-and-second-screen.md,
 * The folder editor): its two lists, each in the order the player sorted
 * it, the cursor on either, the line A marked. BN6 writes the folder and
 * the pack back only as the editor is left, so what a swap did is here
 * alone until then. */
#ifndef CW_FOLDER_EDITOR_H
#define CW_FOLDER_EDITOR_H

#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

typedef enum { EDIT_FOLDER, EDIT_PACK, EDIT_SIDES } EditSide;

/* What it does: its lists take the keys, or it is between two things (it
 * fades in, slides from one list to the other, closes), or a message
 * stands over it, or one of its menus. SELECT's asks for the Regular chip
 * or a TagChip: the chat box says so first, which A pages, then the
 * folder's lines take the cursor and A */
typedef enum { EDITOR_TAKES, EDITOR_BUSY, EDITOR_MESSAGE, EDITOR_MENU, EDITOR_PROMPT, EDITOR_ASKS } EditorDoes;

typedef struct {
	EditorDoes does;
	EditSide side;                 /* the list the cursor is on, or slides to */
	int at[EDIT_SIDES];            /* the line under the cursor in either, */
	int scroll[EDIT_SIDES];        /* ... that list's scroll, */
	int count[EDIT_SIDES];         /* ... and its lines (30 the folder's) */
	EditSide held_side;            /* the line A marked: its list, */
	int held;                      /* ... and the line; -1 none */
	int regular, tag[2];           /* the Regular chip's line and the TagChips', -1 none */
} FolderEditor;

/* The editor as it stands; false where it is not open. Not the folder
 * looked at from the folders' list, which is the same screen with the
 * lists alone: A leaves that one. */
bool folder_editor_now(FolderEditor *e);
/* Line `i` of a list: its chip as a folder's entry (chip_entry.h), 0 an
 * empty slot or no such line, and into `copies` (NULL none) how many */
uint16_t folder_editor_line(EditSide side, int i, int *copies);
/* For a headless run's state, where it is open: the side and the lines
 * under its cursors, the Regular chip's, the TagChips' and the one marked,
 * the folder's chips and the pack's first */
void folder_editor_describe(FILE *f);

#endif
