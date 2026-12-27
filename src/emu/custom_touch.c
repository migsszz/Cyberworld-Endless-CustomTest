/* custom_touch.h. Where a finger is comes from BN6's own places in the
 * window, and how its cursor gets there from the neighbours each of the
 * window's elements names (docs/rom/battle.md, The Custom screen's
 * window): the shortest way of DOWN, LEFT, RIGHT and START, which goes to
 * OK; never UP, which opens CROSSSELECT from the top row. */
#include "custom_touch.h"

#include <string.h>

#include "bn5.h"
#include "bn5_capsules.h"
#include "bn6_custom.h"
#include "custom_below.h"
#include "emu.h"
#include "platform.h"

/* BN6 takes a direction on the second frame it is held (the repeat's
 * halfword, 0x08000404), so each key is held for two and let go for one */
#define KEY_FRAMES  2
#define LOOK_FRAMES 30   /* a finger down longer than this only looked */
#define WAIT_FRAMES 90   /* what BN6 does meanwhile (CROSSSELECT's slide) is waited for this long */
#define TODO_MOST   6    /* taps one after another, each done in its turn */

typedef enum { AT_NONE, AT_ELEMENT, AT_CROSS, AT_PICK, AT_TAB } Kind;
typedef struct { Kind kind; int which; } Place;

static struct {
	Place todo[TODO_MOST];   /* tapped, to be taken */
	int ntodo;
	Place look;              /* under the finger, to be looked at */
	Place began;             /* where it came down, */
	uint64_t since;          /* ... and the frame */
	bool down;               /* it is */
	uint32_t key;            /* the key of ours held, */
	int left;                /* ... and the frames of it left, its rest too */
	int waited;
} T;

static int screen(uint32_t at) { return emu_read8(at); }
static int element(int e, uint32_t part) { return emu_read8(BN6_CUSTOM_ELEMENTS + (uint32_t)e * BN6_ELEMENT_SIZE + part); }

static Place place(Kind kind, int which) { return (Place){ kind, which }; }
static bool same(Place a, Place b) { return a.kind == b.kind && a.which == b.which; }

/* What stands at (x, y) of the window now */
static Place place_at(int x, int y) {
	int mode = screen(BN6_CUSTOM_MODE);
	if (x < 0 || y < 0 || x >= CUSTOM_BELOW_W || y >= CUSTOM_BELOW_H) return place(AT_NONE, 0);
	if (x >= BN6_WINDOW_OK_X && y >= BN6_WINDOW_OK_Y) return place(AT_ELEMENT, y < BN6_WINDOW_EMBLEM_Y ? BN6_CUSTOM_OK : BN6_CUSTOM_EMBLEM);
	if (x >= BN6_WINDOW_OK_X) {
		int pick = (y - BN6_WINDOW_PICKS_Y) / BN6_WINDOW_PICK_H;
		return y >= BN6_WINDOW_PICKS_Y && pick < BN6_CUSTOM_PICKS_MOST ? place(AT_PICK, pick) : place(AT_NONE, 0);
	}
	if (y >= BN6_WINDOW_SLOT_Y) {
		int col = (x - BN6_WINDOW_SLOT_X) / BN6_WINDOW_SLOT_W, row = (y - BN6_WINDOW_SLOT_Y) / BN6_WINDOW_SLOT_H;
		if (x < BN6_WINDOW_SLOT_X || col > 4 || row > 1) return place(AT_NONE, 0);
		int e = row * 5 + col, type = element(e, BN6_ELEMENT_TYPE);
		/* (a button of two places' right half is the button too) */
		return place(AT_ELEMENT, e - (type == BN6_TYPE_SHUFFLE + 1 || type == BN6_TYPE_BUTTON + 1));
	}
	if (x >= BN6_WINDOW_CARD_W) return place(AT_NONE, 0);
	if (y >= BN6_WINDOW_TAB_Y) return place(AT_TAB, 0);
	int row = (y - BN6_WINDOW_CROSS_Y) / BN6_WINDOW_CROSS_H;
	if (mode != BN6_MODE_CROSS || y < BN6_WINDOW_CROSS_Y || row >= screen(BN6_CUSTOM_SCREEN + BN6_CROSS_SCREEN_COUNT)) return place(AT_NONE, 0);
	return place(AT_CROSS, row);
}

/* The key that takes BN6's cursor from element `from` a step nearer to
 * `to`: 0 where it is there, or no way leads to it */
static uint32_t way(int from, int to) {
	uint32_t first[BN6_ELEMENTS] = { 0 };
	int queue[BN6_ELEMENTS], n = 0;
	bool seen[BN6_ELEMENTS] = { false };
	if (from >= BN6_ELEMENTS || to >= BN6_ELEMENTS || from == to) return 0;
	seen[from] = true;
	queue[n++] = from;
	for (int i = 0; i < n && !seen[to]; ++i) {
		int e = queue[i];
		const struct { uint32_t key; int to; } step[] = { { KEY_DOWN, element(e, BN6_ELEMENT_DOWN) }, { KEY_LEFT, element(e, BN6_ELEMENT_LEFT) },
			{ KEY_RIGHT, element(e, BN6_ELEMENT_RIGHT) }, { KEY_START, BN6_CUSTOM_OK } };
		for (size_t k = 0; k < sizeof step / sizeof *step; ++k) {
			int next = step[k].to;
			if (next >= BN6_ELEMENTS || seen[next]) continue;
			seen[next] = true;
			first[next] = first[e] ? first[e] : step[k].key;
			queue[n++] = next;
		}
	}
	return first[to];
}

/* How many times B gives back what was taken at element `e`, with all taken
 * after it: 0 where nothing was. From the last pick on, each with the
 * capsule on it, ColonelSoul's chip out of his button in its turn */
static int backs(int e) {
	int n = 0, k = screen(BN6_CUSTOM_PICKED);
	bool colonel = emu_read8(BN6_SOULS + BN6_SOUL_ID) == BN5_NAVI_COLONEL;
	int button = colonel && element(BN6_BUTTON_AT, BN6_ELEMENT_STATE) == BN6_BUTTON_TAKEN ? element(BN6_BUTTON_AT, BN6_BUTTON_PICK) : -1;
	for (k = k < BN6_CUSTOM_PICKS_MOST ? k : BN6_CUSTOM_PICKS_MOST; k >= 0; --k) {
		if (k == button) {
			++n;
			if (e == BN6_BUTTON_AT) return n;
		}
		if (!k) break;
		++n;
		int slot = screen(BN6_CUSTOM_PICKS + (uint32_t)k - 1);
		int capsule = element(slot, BN6_ELEMENT_TYPE) ? 0 : element(slot, BN5_ELEMENT_CAPSULE_ON);
		if (slot == e || (capsule && capsule == e)) return n;
	}
	return 0;
}

/* Whether UP opens CROSSSELECT here (0x08028B92 on) */
static bool crosses_there(void) {
	return screen(BN6_CUSTOM_SCREEN + BN6_CROSS_SCREEN_COUNT) && !screen(BN6_CUSTOM_NAVI) && !screen(BN6_CUSTOM_EMBLEM_TAKEN);
}

/* The next key toward `p`, `take` to take it there; `done` with the last
 * one, or where there is nothing to press */
static uint32_t toward_chips(Place p, bool take, bool *done) {
	int at = screen(BN6_CUSTOM_CURSOR), picked = screen(BN6_CUSTOM_PICKED);
	/* (what is taken is given back, with all taken after it: a pick by its place in the hand or its own, with no pick a Cross) */
	int e = p.kind == AT_ELEMENT ? p.which : p.kind == AT_PICK && p.which < picked ? screen(BN6_CUSTOM_PICKS + (uint32_t)p.which) : -1;
	int n = !take ? 0 : e >= 0 ? backs(e) : p.kind == AT_PICK && !picked && screen(BN6_CUSTOM_CROSS_TAKEN);
	uint32_t key = p.kind == AT_ELEMENT ? way(at, p.which) : 0;
	*done = !key && n <= 1;
	if (key || n) return key ? key : KEY_B;
	if (p.kind == AT_ELEMENT) return take && at == p.which ? KEY_A : 0;
	if (p.kind == AT_TAB && take && crosses_there()) {
		*done = at <= 4 || at == BN6_CUSTOM_OK;
		return *done ? KEY_UP : KEY_START;
	}
	*done = true;
	return 0;
}

static uint32_t toward_cross(Place p, bool take, bool *done) {
	*done = true;
	if (p.kind != AT_CROSS) {
		/* (out of CROSSSELECT first, to the chips under it) */
		*done = p.kind == AT_TAB;
		return take ? KEY_B : 0;
	}
	int at = screen(BN6_CUSTOM_CROSS_ROW);
	if (at == p.which) return take ? KEY_A : 0;
	*done = false;
	return at < p.which ? KEY_DOWN : KEY_UP;
}

void custom_touch_finger(bool on, int x, int y) {
	Place p = on ? place_at(x, y) : place(AT_NONE, 0);
	if (on && !T.down) {
		T.began = p;
		T.since = P.frame;
	}
	if (!same(p, T.began)) T.began = place(AT_NONE, 0);   /* (slid off: it looks at what it is on now) */
	T.down = on;
	T.look = p;
}

void custom_touch_tap(int x, int y) {
	Place p = place_at(x, y);
	/* (one that came and went between two frames was never seen down) */
	bool quick = !T.down || (same(p, T.began) && P.frame - T.since <= LOOK_FRAMES);
	if (quick && p.kind != AT_NONE && T.ntodo < TODO_MOST) T.todo[T.ntodo++] = p;
	T.look = place(AT_NONE, 0);
}

static void drop(void) {
	memmove(T.todo, T.todo + 1, sizeof T.todo - sizeof T.todo[0]);
	--T.ntodo;
	T.waited = 0;
}

uint32_t custom_touch_keys(uint32_t keys) {
	if (keys || !custom_below_up()) {
		T.ntodo = T.left = 0;
		return keys;
	}
	if (T.left > 0) return --T.left ? T.key : 0;
	bool take = T.ntodo > 0, done;
	Place p = take ? T.todo[0] : T.look;
	if (p.kind == AT_NONE) return 0;
	int mode = screen(BN6_CUSTOM_MODE);
	if (mode != BN6_MODE_CHIPS && mode != BN6_MODE_CROSS) {
		if (take && ++T.waited > WAIT_FRAMES) T.ntodo = 0;
		return 0;
	}
	T.key = mode == BN6_MODE_CROSS ? toward_cross(p, take, &done) : toward_chips(p, take, &done);
	if (done && take) drop();
	if (T.key) T.left = KEY_FRAMES;
	return T.key;
}
