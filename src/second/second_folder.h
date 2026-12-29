/* The folders' panel (second_folder.c, issue #75): the folder as pictures,
 * as BN5 DS's editor shows it on its second screen, its makeup, and the
 * pack under it, a page at a time. */
#ifndef CW_SECOND_FOLDER_H
#define CW_SECOND_FOLDER_H

#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

#include "gfx.h"

/* Where it has its parts in a w x h picture. Its chips stand in rows of
 * `cols`, each in a place `cw` x `ch` with its picture `z` times as large:
 * the folder's thirty, and as many rows of the pack's as there is room for */
typedef struct {
	SDL_Rect body, folder, pack;
	SDL_Rect back, next;             /* the arrows that turn the pack's page, where there is more than one */
	int cols, cw, ch, z, rows;
	int name, makeup, lines, pack_name;   /* the y of the folder's name, its makeup and the pack's name; the makeup's lines */
	bool bare;                       /* the PET's frame without its strip, whose height the pack's second row needs */
} FolderPlaces;
FolderPlaces second_folder_places(int w, int h);
/* The pack's lines a page of it holds */
static inline int second_folder_page(const FolderPlaces *p) { return p->cols * p->rows; }

void second_folder_draw(const FolderPlaces *p);

/* What the folder is made of in three lines from (x, y) to `right`: its
 * codes (`code`, 0-26, lit; -1 none), its elements, its Megas and Gigas
 * against the limits; the y under them */
int second_folder_makeup(int x, int y, int right, int code);

/* ---- a finger on it (second_folder_touch.c): the pack's pages slid and
 * turned, and in BN6's folder editor chips taken by a tap and carried from
 * one list to the other, as BN5 DS's stylus carries them
 * (docs/engine/second-screen.md, The folder by touch). BN6 does it, by its
 * own keys (folder_touch.h) ---- */

/* Once a frame while the panel is up, its facts read (second_read_folder):
 * the finger taken up, and what the panel shows of it and the pack's page
 * it is on put into S2; whether it is at work, what changes then to be
 * drawn at once. `fresh`: another screen of BN6's than the frame before */
bool second_folder_touch_update(bool fresh);
/* The keys of this frame with the finger's */
uint32_t second_folder_touch_keys(uint32_t keys);
/* For a headless run's state, in the editor: the pack's page, the chip carried */
void second_folder_touch_describe(FILE *f);

#endif
