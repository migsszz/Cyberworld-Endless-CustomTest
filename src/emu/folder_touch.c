/* folder_touch.h. The cursor's way in a list is BN6's own (bn6f
 * sub_811F7F8): UP and DOWN a line, L and R the list's height, LEFT and
 * RIGHT to the other list, which slides there in some fifteen frames. */
#include "folder_touch.h"

#include <stdlib.h>
#include <string.h>

#include "bn6_pet.h"
#include "emu.h"

/* (each key held for the two frames BN6 needs to take a direction, and let go for one: custom_touch.c) */
#define KEY_FRAMES  2
#define KEY_REST    1
#define PAGE_REST   20   /* ... after A on a chat box so long: pressed again as that closes, it had been taken for the list */
#define WAIT_MOST  240   /* a deed not done in so many looks at it (a key each, or a frame BN6 is busy) is let be, and those after it */
#define TODO_MOST  8

typedef struct { FolderDeed deed; EditSide side; int i; uint16_t chip; } Todo;

static struct {
	Todo todo[TODO_MOST];
	int ntodo;
	EditSide look_side;      /* the line the finger rests on, */
	int look;                /* ... -1 none */
	uint32_t key;            /* the key of ours held, */
	int left, rest;          /* ... the frames of it left with its rest, and that */
	int waited;
} T = { .look = -1 };

void folder_touch_do(FolderDeed deed, EditSide side, int i) {
	if (T.ntodo == TODO_MOST) return;
	T.todo[T.ntodo++] = (Todo){ deed, side, i, folder_editor_line(side, i, NULL) };
	T.look = -1;
}

void folder_touch_look(EditSide side, int i) {
	T.look_side = side;
	T.look = i;
}

bool folder_touch_busy(void) { return T.ntodo > 0; }

bool folder_touch_toward(EditSide *side, int *i) {
	if (!T.ntodo || T.todo[0].deed == FOLDER_LET_GO || T.todo[0].deed == FOLDER_PAGE) return false;
	*side = T.todo[0].side;
	*i = T.todo[0].i;
	return true;
}

static void forget(void) {
	T.ntodo = T.left = T.waited = 0;
	T.look = -1;
}

static void done(void) {
	memmove(T.todo, T.todo + 1, sizeof T.todo - sizeof T.todo[0]);
	--T.ntodo;
	T.waited = 0;
}

/* The line a deed is about, where it stands now: a pack's that a change
 * before it moved, by its chip; -1 gone */
static int line_now(const FolderEditor *e, const Todo *t) {
	if (t->side == EDIT_FOLDER) return t->i < e->count[EDIT_FOLDER] ? t->i : -1;
	if (!t->chip || folder_editor_line(EDIT_PACK, t->i, NULL) == t->chip) return t->chip ? t->i : -1;
	for (int i = 0; i < e->count[EDIT_PACK]; ++i)
		if (folder_editor_line(EDIT_PACK, i, NULL) == t->chip) return i;
	return -1;
}

/* The key that takes BN6's cursor a step nearer to line `i` of a list, 0
 * there: L or R where the list's height takes it nearer than a line does */
static uint32_t way(const FolderEditor *e, EditSide side, int i) {
	if (e->side != side) return side == EDIT_PACK ? KEY_RIGHT : KEY_LEFT;
	const int at = e->at[side], left = abs(i - at);
	int page = i > at ? e->count[side] - BN6_EDIT_ROWS - e->scroll[side] : e->scroll[side];
	page = page < 0 ? 0 : page > BN6_EDIT_ROWS ? BN6_EDIT_ROWS : page;
	if (!left) return 0;
	bool leap = abs(left - page) < left - 1;
	if (i > at) return leap ? KEY_R : KEY_DOWN;
	return leap ? KEY_L : KEY_UP;
}

/* The next key of the first deed; it is done with the last one, or where
 * there is nothing to press */
static uint32_t deed_key(const FolderEditor *e) {
	const Todo t = T.todo[0];
	const int i = line_now(e, &t);
	bool any = e->held >= 0, it = any && e->held_side == t.side && e->held == i;
	/* (a mark in the way: another line's of the same list, which A would change places with, or any at all for a chip lifted) */
	bool in_way = t.deed == FOLDER_LIFT ? any && !it : t.deed == FOLDER_TAKE && any && !it && e->held_side == t.side;
	bool nothing = t.deed == FOLDER_LIFT ? it : t.deed == FOLDER_PUT ? !any || e->held_side == t.side : t.deed == FOLDER_SEND && !it;
	if (t.deed == FOLDER_LET_GO || t.deed == FOLDER_PAGE || i < 0 || nothing) {
		done();
		/* (B with no mark would leave the editor) */
		return t.deed == FOLDER_LET_GO && any ? KEY_B : 0;
	}
	if (in_way) return KEY_B;
	uint32_t key = way(e, t.side, i);
	if (key) return key;
	done();
	return KEY_A;
}

/* Whether the first deed answers BN6 where it asks for the Regular chip or
 * a TagChip: one of the folder's tapped does, nothing else */
static bool answers(void) { return T.ntodo && T.todo[0].deed == FOLDER_TAKE && T.todo[0].side == EDIT_FOLDER; }

/* ... and its next key */
static uint32_t answer_key(const FolderEditor *e) {
	const int i = answers() ? line_now(e, &T.todo[0]) : -1;
	uint32_t key = i < 0 ? 0 : way(e, EDIT_FOLDER, i);
	if (key) return key;
	done();
	return i < 0 ? 0 : KEY_A;
}

/* The way to the line the finger rests on */
static uint32_t look_key(const FolderEditor *e) {
	bool takes = e->does == EDITOR_TAKES || (e->does == EDITOR_ASKS && T.look_side == EDIT_FOLDER);
	return takes && T.look >= 0 && T.look < e->count[T.look_side] ? way(e, T.look_side, T.look) : 0;
}

/* A on the chat box */
static uint32_t page_key(void) {
	T.rest = PAGE_REST;
	return KEY_A;
}

/* The next key, 0 none. A message up is paged by a tap alone, and what was
 * still to do went with the change it refused; a menu of BN6's over the
 * lists goes with B */
static uint32_t next_key(const FolderEditor *e) {
	if (e->does == EDITOR_MESSAGE || (e->does == EDITOR_PROMPT && !answers())) {
		bool page = T.ntodo && T.todo[0].deed == FOLDER_PAGE;
		forget();
		return page ? page_key() : 0;
	}
	if (!T.ntodo) return look_key(e);
	if (++T.waited > WAIT_MOST) forget();
	else if (e->does == EDITOR_TAKES) return deed_key(e);
	else if (e->does == EDITOR_PROMPT) return page_key();
	else if (e->does == EDITOR_ASKS) return answer_key(e);
	else if (e->does == EDITOR_MENU) return KEY_B;
	return 0;
}

uint32_t folder_touch_keys(uint32_t keys) {
	FolderEditor e;
	if (keys) forget();
	if (keys || (!T.ntodo && T.look < 0 && !T.left)) return keys;
	if (!folder_editor_now(&e)) {
		forget();
		return 0;
	}
	if (T.left > 0) return --T.left >= T.rest ? T.key : 0;
	T.rest = KEY_REST;
	T.key = next_key(&e);
	if (T.key) T.left = KEY_FRAMES - 1 + T.rest;
	return T.key;
}
