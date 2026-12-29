/* second_folder.h: the finger on the panel */
#include "second_folder.h"

#include <stdlib.h>
#include <string.h>

#include "chip_entry.h"
#include "folder_touch.h"
#include "platform.h"
#include "second_read.h"
#include "second_state.h"

#define SHOW_FRAMES 3    /* a finger at rest this long has the cursor's frame under it, */
#define LOOK_FRAMES 8    /* ... this long, BN6's cursor there too, its card on the top screen; */
#define TAP_FRAMES  30   /* ... let go within this it took the chip, later it only looked */
#define FLICK       4    /* the pixels a frame at which a finger let go turns the page, however short its slide */
#define SOON_FRAMES 30   /* what changes this long after it is drawn at once: BN6 has done by then what it was asked */

/* What stands at a pixel: a line of either list (an empty slot of the folder's too), the pack's room with no chip
 * there, an arrow of its page */
typedef enum { ON_NOTHING, ON_LINE, ON_ROOM, ON_BACK, ON_NEXT } SpotKind;
typedef struct { SpotKind kind; EditSide side; int i; uint16_t chip; } Spot;

/* What a finger that is down does: rests, slides the pack's page, carries a chip, or none of them */
typedef enum { RESTS, SLIDES, CARRIES, WANDERS } Gesture;

static struct {
	bool down;
	Gesture does;
	Spot began;       /* what it came down on, */
	int x, y;         /* ... where (a slide's: where that began), */
	uint64_t since;   /* ... and the frame */
	int slid;         /* the page's shift as the slide began, */
	int last, speed;  /* ... the finger's x a frame ago and its pixels a frame */
	int followed;     /* the pack's line under BN6's cursor as the page came to it, -1 none */
	int soon;         /* the frames of SOON_FRAMES left */
} F;

static int pages(const FolderPlaces *p) { return SDL_max(1, (S2.pack_lines + second_folder_page(p) - 1) / second_folder_page(p)); }
static bool within(const SDL_Rect *r, int x, int y) { return SDL_PointInRect(&(SDL_Point){ x, y }, r); }

static Spot line_spot(EditSide side, int i) { return (Spot){ ON_LINE, side, i, folder_editor_line(side, i, NULL) }; }

static Spot spot_at(const FolderPlaces *p, int x, int y) {
	if (within(&p->folder, x, y)) {
		int i = (y - p->folder.y) / p->ch * p->cols + (x - p->folder.x) / p->cw;
		return i < BN6_FOLDER_ENTRIES ? line_spot(EDIT_FOLDER, i) : (Spot){ ON_NOTHING, 0, 0, 0 };
	}
	if (pages(p) > 1 && within(&p->back, x, y)) return (Spot){ ON_BACK, EDIT_PACK, 0, 0 };
	if (pages(p) > 1 && within(&p->next, x, y)) return (Spot){ ON_NEXT, EDIT_PACK, 0, 0 };
	if (y < p->pack_name) return (Spot){ ON_NOTHING, 0, 0, 0 };
	/* (on the page shown, or as it slides the one beside it) */
	int px = x - p->pack.x - S2.pack_shift, beside = px < 0 ? -1 : px >= p->pack.w;
	int i = (S2.pack_page + beside) * second_folder_page(p) + (y - p->pack.y) / p->ch * p->cols + (px - beside * p->pack.w) / p->cw;
	if (!within(&p->pack, x, y) || i < 0 || i >= S2.pack_lines) return (Spot){ ON_ROOM, EDIT_PACK, 0, 0 };
	return line_spot(EDIT_PACK, i);
}

/* The page beside the one shown, its picture where it stands: it slides in from there */
static void turn(const FolderPlaces *p, int by) {
	if (S2.pack_page + by < 0 || S2.pack_page + by >= pages(p)) return;
	S2.pack_page += by;
	S2.pack_shift += by * p->pack.w;
}

static void slide_ends(const FolderPlaces *p) {
	int far = S2.pack_shift, quick = F.speed;
	if (far > 0 ? far > p->pack.w / 4 || quick >= FLICK : far < 0 && (far < -p->pack.w / 4 || quick <= -FLICK)) turn(p, far > 0 ? -1 : 1);
}

static void carry(const Spot *s) {
	bool folder = s->side == EDIT_FOLDER;
	folder_touch_do(FOLDER_LIFT, s->side, s->i);
	S2.carried = (SecondCarried){ .chip = s->chip, .from = folder ? s->i : -1, .pack_from = folder ? -1 : s->i, .over = -1, .pack_over = -1 };
}

/* The chip carried is let go over `s`: put for the chip there, or in the pack's room, where that is of the other list;
 * back on its own place it stays marked, as a tap leaves it; else its mark goes */
static void put_down(const Spot *s) {
	bool other = s->side != F.began.side;
	S2.carried.down = other && (s->kind == ON_LINE || s->kind == ON_ROOM);
	if (S2.carried.down && s->kind == ON_LINE) folder_touch_do(FOLDER_PUT, s->side, s->i);
	else if (S2.carried.down) folder_touch_do(FOLDER_SEND, F.began.side, F.began.i);
	else {
		if (other || s->kind != ON_LINE || s->i != F.began.i) folder_touch_do(FOLDER_LET_GO, s->side, 0);
		S2.carried.chip = 0;
	}
}

static void tapped(const FolderPlaces *p, const FolderEditor *e, const Spot *s) {
	bool answer = s->kind == ON_LINE && s->side == EDIT_FOLDER;
	if (e && (e->does == EDITOR_MESSAGE || (e->does == EDITOR_PROMPT && !answer))) folder_touch_do(FOLDER_PAGE, s->side, 0);
	else if (s->kind == ON_BACK || s->kind == ON_NEXT) turn(p, s->kind == ON_NEXT ? 1 : -1);
	else if (e) folder_touch_do(s->kind == ON_LINE ? FOLDER_TAKE : FOLDER_LET_GO, s->side, s->i);
}

/* Whether the finger came down on a chip it may carry off: not from under a message, nor where BN6 asks for one */
static bool may_carry(const FolderEditor *e) {
	bool asked = !e || e->does == EDITOR_MESSAGE || e->does == EDITOR_PROMPT || e->does == EDITOR_ASKS;
	return !asked && F.began.kind == ON_LINE && F.began.chip;
}

/* A finger down has gone further than it does at rest: along the pack it slides its page, else it carries off the
 * chip it came down on */
static void sets_off(const FolderPlaces *p, const FolderEditor *e, int x, int dx, int dy) {
	if (F.began.side == EDIT_PACK && F.began.kind != ON_NOTHING && pages(p) > 1 && abs(dx) > abs(dy)) {
		F.does = SLIDES;
		F.x = x;
		F.slid = S2.pack_shift;
	} else if (may_carry(e)) {
		F.does = CARRIES;
		carry(&F.began);
	} else F.does = WANDERS;
}

static void slides(const FolderPlaces *p, int x) {
	int to = F.slid + x - F.x;
	/* (past the first and the last page it gives a third of the way) */
	if ((to > 0 && !S2.pack_page) || (to < 0 && S2.pack_page == pages(p) - 1)) to /= 3;
	S2.pack_shift = SDL_clamp(to, -p->pack.w, p->pack.w);
	F.speed = (F.speed + x - F.last) / 2;
}

static void carries(const FolderPlaces *p, int x, int y) {
	Spot s = spot_at(p, x, y);
	bool there = s.kind == ON_LINE && s.side != F.began.side;
	S2.carried.x = x;
	S2.carried.y = y;
	S2.carried.over = there && s.side == EDIT_FOLDER ? s.i : -1;
	S2.carried.pack_over = there && s.side == EDIT_PACK ? s.i : -1;
	folder_touch_look(s.side, there ? s.i : -1);
}

static void finger_down(const FolderPlaces *p, const FolderEditor *e, int x, int y) {
	const int slop = 4 + 2 * p->z;
	if (!F.down) {
		F.down = true;
		F.does = RESTS;
		F.began = spot_at(p, x, y);
		F.x = F.last = x;
		F.y = y;
		F.speed = 0;
		F.since = P.frame;
	}
	if (F.does == RESTS && (abs(x - F.x) > slop || abs(y - F.y) > slop)) sets_off(p, e, x, x - F.x, y - F.y);
	/* (one that slid the page on its way up out of the pack has its chip with it) */
	if (F.does == SLIDES && y < p->pack_name && may_carry(e)) {
		F.does = CARRIES;
		carry(&F.began);
	}
	if (F.does == SLIDES) slides(p, x);
	else if (F.does == CARRIES) carries(p, x, y);
	else if (F.does == RESTS && e && F.began.kind == ON_LINE && P.frame - F.since >= LOOK_FRAMES) folder_touch_look(F.began.side, F.began.i);
	F.last = x;
}

/* The finger is gone: let go at (x, y), or `lost` with no word of where */
static void finger_up(const FolderPlaces *p, const FolderEditor *e, bool lost, int x, int y) {
	Spot s = lost ? (Spot){ ON_NOTHING, EDIT_FOLDER, 0, 0 } : spot_at(p, x, y);
	if (F.down && F.does == SLIDES) slide_ends(p);
	else if (F.down && F.does == CARRIES) put_down(&s);
	/* (one that came and went between two frames was never seen down) */
	else if (!lost && (!F.down || (F.does == RESTS && P.frame - F.since <= TAP_FRAMES))) tapped(p, e, &s);
	folder_touch_look(EDIT_FOLDER, -1);
	F.down = false;
}

/* The page goes on to its place by itself, and to BN6's cursor where the buttons took that to another */
static void page_follows(const FolderPlaces *p) {
	if (!F.down || F.does != SLIDES) S2.pack_shift = S2.pack_shift * 2 / 3;
	int at = S2.pack_side && !F.down && !folder_touch_busy() ? S2.pack_entry : -1;
	if (at >= 0 && at != F.followed && at / second_folder_page(p) != S2.pack_page) {
		S2.pack_page = at / second_folder_page(p);
		S2.pack_shift = 0;
	}
	if (!F.down && !folder_touch_busy()) F.followed = at;
	if (S2.pack_page < pages(p)) return;
	S2.pack_page = pages(p) - 1;
	S2.pack_shift = 0;
}

/* The cursor's frame is at once where the finger is, or on what is still to be done, BN6's own a moment behind it */
static void cursor_shown(void) {
	EditSide side = F.began.side;
	int i = F.began.i;
	if (!folder_touch_toward(&side, &i) && !(F.down && F.does == RESTS && F.began.kind == ON_LINE && P.frame - F.since >= SHOW_FRAMES)) return;
	S2.pack_side = side == EDIT_PACK;
	S2.entry = side == EDIT_FOLDER ? i : -1;
	S2.pack_entry = side == EDIT_PACK ? i : -1;
}

bool second_folder_touch_update(bool fresh) {
	int x = 0, y = 0, w, h;
	if (fresh) {
		memset(&F, 0, sizeof F);
		F.followed = -1;
		S2.pack_page = S2.pack_shift = 0;
		S2.carried.chip = 0;
	}
	platform_second_size(&w, &h);
	FolderPlaces p = second_folder_places(w, h);
	FolderEditor now;
	const FolderEditor *e = folder_editor_now(&now) ? &now : NULL;
	bool let_go = platform_second_tap(&x, &y, &w, &h);
	if (let_go) finger_up(&p, e, false, x, y);
	if (platform_second_finger(&x, &y, &w, &h)) finger_down(&p, e, x, y);
	else if (F.down) finger_up(&p, e, true, 0, 0);
	if (!e || (S2.carried.down && !folder_touch_busy())) S2.carried.chip = 0;
	page_follows(&p);
	if (e) cursor_shown();
	int first = S2.pack_page - (S2.pack_shift > 0), read = second_folder_page(&p) * (S2.pack_shift ? 2 : 1);
	second_read_pack(SDL_max(0, first) * second_folder_page(&p), read);
	if (let_go || F.down || S2.pack_shift || folder_touch_busy()) F.soon = SOON_FRAMES;
	else if (F.soon) --F.soon;
	return F.soon > 0;
}

uint32_t second_folder_touch_keys(uint32_t keys) { return folder_touch_keys(keys); }

/* whether the panel's lists are the editor's as they stand */
static bool shows_editor(void) {
	for (int i = 0; i < BN6_FOLDER_ENTRIES; ++i)
		if (S2.folder[i] != folder_editor_line(EDIT_FOLDER, i, NULL)) return false;
	for (int i = 0; i < S2.npack; ++i)
		if (S2.pack[i] != folder_editor_line(EDIT_PACK, S2.pack_first + i, NULL)) return false;
	return true;
}

void second_folder_touch_describe(FILE *f) {
	int w, h;
	platform_second_size(&w, &h);
	FolderPlaces p = second_folder_places(w, h);
	fprintf(f, "editpage %d/%d\neditpanel %s\n", S2.pack_page + 1, pages(&p), shows_editor() ? "current" : "stale");
	if (!S2.carried.chip) {
		fputs("editcarried none\n", f);
		return;
	}
	fprintf(f, "editcarried %u from %s %d to", chip_entry_id(S2.carried.chip), S2.carried.from >= 0 ? "folder" : "pack", SDL_max(S2.carried.from, S2.carried.pack_from));
	if (S2.carried.over >= 0) fprintf(f, " folder %d\n", S2.carried.over);
	else if (S2.carried.pack_over >= 0) fprintf(f, " pack %d\n", S2.carried.pack_over);
	else fputs(" none\n", f);
}
