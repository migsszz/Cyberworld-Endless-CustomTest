/* buddy_brain.h: he lines up with the nearest foe, charges and shoots, and steps off a panel about to be struck, all at a
 * person's pace */
#include "buddy_brain.h"

#include <stdbool.h>
#include <stdlib.h>

#include "bn6.h"
#include "emu.h"
#include "hook.h"

#define ACTORS     32
#define CHARGED    110   /* iterations B is held for a charged shot */
#define PRESSED    3     /* ... and a step's key is */
#define STEP_GAP   26    /* from one step to the next, */
#define DODGE_GAP  12    /* ... the same out of harm's way */

static struct { uint32_t held, next; uint16_t step; uint32_t until; } B;

void buddy_brain_begin(void) { B.held = B.next = B.until = 0; B.step = 0; }

static uint32_t panel(int x, int y) { return BN6_FIELD_PANELS + (uint32_t)(y * BN6_FIELD_COLUMNS + x) * BN6_PANEL_SIZE; }

/* a panel he may stand on: his side's, whole, MegaMan not on it */
static bool stands(int x, int y) {
	if (x < 1 || x > 6 || y < 1 || y > 3) return false;
	uint32_t lead = hook_read32(BN6_BATTLE_PLAYERS);
	if (lead && hook_read8(lead + BN6_T1_PANEL_X) == x && hook_read8(lead + BN6_T1_PANEL_Y) == y) return false;
	uint32_t p = panel(x, y);
	return hook_read8(p + BN6_PANEL_ALLIANCE) == 0 && hook_read8(p + BN6_PANEL_TYPE) > BN6_PANEL_HOLE;
}

static bool struck(int x, int y) { return hook_read32(panel(x, y) + BN6_PANEL_FLAGS) & BN6_PANEL_STRUCK; }

/* harm on its way to (x, y): the panel struck now, or one of the two before it */
static bool harm(int x, int y) { return struck(x, y) || (x < 6 && struck(x + 1, y)) || (x < 5 && struck(x + 2, y)); }

/* the row of the foe nearest row `y`, 0 none */
static int foe_row(int y) {
	int best = 0;
	for (uint32_t i = 0; i < ACTORS; ++i) {
		uint32_t o = BN6_T1_OBJECTS + i * BN6_T1_SIZE;
		if (!(hook_read8(o) & 1) || hook_read8(o + BN6_T1_ALLIANCE) != 1 || !hook_read16(o + BN6_T1_HP)) continue;
		int row = hook_read8(o + BN6_T1_PANEL_Y);
		if (row >= 1 && row <= 3 && (!best || abs(row - y) < abs(best - y))) best = row;
	}
	return best;
}

static uint16_t step_to(uint32_t tick, uint16_t key, uint32_t gap) {
	B.step = key;
	B.until = tick + PRESSED;
	B.next = tick + gap;
	return key;
}

/* out of (x, y): up or down, else back or on, to a panel nothing comes at; 0 nowhere */
static uint16_t away(int x, int y, uint32_t tick) {
	static const struct { int8_t x, y; uint16_t key; } ways[] = { { 0, -1, KEY_UP }, { 0, 1, KEY_DOWN }, { -1, 0, KEY_LEFT }, { 1, 0, KEY_RIGHT } };
	for (unsigned i = 0; i < 4; ++i) {
		unsigned w = i < 2 ? (i + (tick >> 5)) & 1u : i;
		if (stands(x + ways[w].x, y + ways[w].y) && !harm(x + ways[w].x, y + ways[w].y)) return ways[w].key;
	}
	return 0;
}

/* a step nearer row `row`: up or down, or round MegaMan where he stands in the way; 0 none */
static uint16_t nearer(int x, int y, int row, uint32_t tick) {
	const int to = y + (row > y ? 1 : -1), side = tick >> 6 & 1 ? 1 : -1;
	if (stands(x, to)) return harm(x, to) ? 0 : row > y ? KEY_DOWN : KEY_UP;
	for (int i = 0; i < 2; ++i) {
		const int dx = i ? -side : side;
		if (stands(x + dx, y) && !harm(x + dx, y) && stands(x + dx, to)) return dx > 0 ? KEY_RIGHT : KEY_LEFT;
	}
	return 0;
}

uint16_t buddy_brain(uint32_t he, uint32_t tick) {
	int x = hook_read8(he + BN6_T1_PANEL_X), y = hook_read8(he + BN6_T1_PANEL_Y), row = foe_row(y);
	uint16_t keys = tick < B.until ? B.step : 0;
	if (!keys && tick >= B.next && hook_read8(he + BN6_T1_ACTION) == BN6_MEGAMAN_READY) {
		uint16_t key = harm(x, y) ? away(x, y, tick) : 0;
		if (key) keys = step_to(tick, key, DODGE_GAP);
		else if (row && row != y && (key = nearer(x, y, row, tick))) keys = step_to(tick, key, STEP_GAP);
	}
	/* (B held till the shot is charged and a foe is in his row, then let go for one iteration) */
	if (!row || (B.held >= CHARGED && row == y && !keys)) { B.held = 0; return keys; }
	++B.held;
	return keys | KEY_B;
}
