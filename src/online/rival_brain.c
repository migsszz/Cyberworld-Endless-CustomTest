/* rival_brain.h: he lines up with MegaMan, fires, holds a charge for the moment he is before him, uses the chip he was dealt
 * where it reaches, steps away for a moment after each, and off a panel about to be struck, all at a person's pace */
#include "rival_brain.h"

#include <stdlib.h>

#include "bn6.h"
#include "bn6_chips.h"
#include "bn6_forms.h"
#include "bn6_link.h"
#include "bn6_panels.h"
#include "bytes.h"
#include "chips.h"
#include "emu.h"
#include "hook.h"

/* (a side across from MegaMan has its keys as its player sees them: right towards him) */
#define FORWARD    KEY_RIGHT
#define BACK       KEY_LEFT
#define CHARGED    110   /* iterations B is held for a charged shot */
#define PRESSED    3     /* ... and a step's key is */
#define STEP_GAP   38    /* from one step to the next, */
#define DODGE_GAP  26    /* ... the same out of harm's way, */
#define DEAL_FIRST 240   /* ... his first chip dealt, */
#define DEAL_EACH  420   /* ... and the next after one is used */
#define GIVES_UP   240   /* ... and a blade nobody came within reach of is swung for the next */
#define TAPPED     26    /* ... B let go and pressed again for a plain shot, one to three of them as he lines up */
#define RESTS      90    /* ... and he keeps out of MegaMan's row after an attack */
#define SHIELD_EACH 300  /* his shield out again so long after, where he has one: BN6's B and back, */
#define SHIELD_UP  14    /* ... up so long before B throws it, */
#define SHIELD_ALL 22    /* ... and all of its keys */
#define AIMS       30    /* a blade's panels lit before he swings, as BN6's own swordsmen's are in their wind-up, */
#define AIM_BLINK  4     /* ... so long on and so long off */
#define FRONT      4     /* his side's first column */

/* What he does with a chip: the plain one his own, EX one more by how he fights, each in its turn, and SP AreaGrab too and,
 * once, a barrier as his HP is half gone (docs/game/meta/custom-crosses.md, Met in a run) */
enum { OWN_CHIP, SECOND, GRAB, GUARD, MOVES };
#define REACHES    3     /* ... the columns to where a step's blade or a bomb lands */
static const uint8_t second[3][3] = {   /* by style, by version */
	[RIVAL_SABER] = { 0, BN6_CHIP_STEPSWRD, BN6_CHIP_STEPSWRD }, [RIVAL_GUN] = { 0, BN6_CHIP_SPREADR2, BN6_CHIP_SPREADR3 }, [RIVAL_AREA] = { 0, BN6_CHIP_ENERGBOM, BN6_CHIP_ENERGBOM },
};
/* (a gun's and a saber's, by his version) */
static const uint8_t guns[3] = { BN6_CHIP_CANNON, BN6_CHIP_HICANNON, BN6_CHIP_MCANNON };
static const uint8_t blades[3] = { BN6_CHIP_WIDESWRD, BN6_CHIP_LONGSWRD, BN6_CHIP_LONGSWRD };
static const uint8_t quicker[3] = { 0, 20, 40 };   /* percent off all his waits */

static struct { uint32_t held, next, deal, dealt, aim; uint16_t step; uint32_t until, rest, tap, shield, seq; int taps, tier, at, move, turn, moves; bool blade, chip, guarded; RivalWay w; } B;

void rival_brain_begin(const RivalWay *way) {
	B = (__typeof__(B)){ .deal = DEAL_FIRST, .shield = SHIELD_EACH, .w = *way, .tier = way->tier < 0 ? 0 : way->tier > 2 ? 2 : way->tier };
}

static uint32_t panel(int x, int y) { return BN6_FIELD_PANELS + (uint32_t)(y * BN6_FIELD_COLUMNS + x) * BN6_PANEL_SIZE; }

static bool stands(int x, int y) {
	if (x < 1 || x > 6 || y < 1 || y > 3) return false;
	uint32_t p = panel(x, y);
	return hook_read8(p + BN6_PANEL_ALLIANCE) == 1 && hook_read8(p + BN6_PANEL_TYPE) > BN6_PANEL_HOLE;
}

static bool struck(int x, int y) { return hook_read32(panel(x, y) + BN6_PANEL_FLAGS) & BN6_PANEL_STRUCK; }

/* harm on its way to (x, y): the panel struck now, or the one before it on MegaMan's side */
static bool harm(int x, int y) { return struck(x, y) || (x > 1 && struck(x - 1, y)); }

static uint32_t wait(uint32_t n) { return n * (100u - quicker[B.tier]) / 100u; }

static uint16_t step_to(uint32_t tick, uint16_t key, uint32_t gap) {
	B.step = key;
	B.until = tick + PRESSED;
	B.next = tick + wait(gap);
	return key;
}

static uint16_t away(int x, int y, uint32_t tick) {
	static const struct { int8_t x, y; uint16_t key; } ways[] = { { 0, -1, KEY_UP }, { 0, 1, KEY_DOWN }, { 1, 0, BACK }, { -1, 0, FORWARD } };
	for (unsigned i = 0; i < 4; ++i) {
		unsigned w = i < 2 ? (i + (tick >> 5)) & 1u : i;
		if (stands(x + ways[w].x, y + ways[w].y) && !harm(x + ways[w].x, y + ways[w].y)) return ways[w].key;
	}
	return 0;
}

/* (his second blade steps and his bomb flies so far, and no nearer) */
static bool far_one(void) { return B.move == SECOND && B.w.style != RIVAL_GUN; }

/* the column he means to stand in: so far from MegaMan in `col` for what lands there; the front with a blade in hand, or for a
 * saber's rush; the back for a shot over an area */
static int column(int col, uint32_t tick) {
	if (far_one()) return col + REACHES > 6 ? 6 : col + REACHES < FRONT ? FRONT : col + REACHES;
	if (B.blade) return FRONT;
	const int beat = (int)(tick >> 8 & 1);
	return B.w.style == RIVAL_SABER ? FRONT + beat : B.w.style == RIVAL_AREA ? FRONT + 2 - beat : FRONT + 1 + beat;
}

/* towards where he means to be: MegaMan's row, another than it while he rests (`off`), and his column; 0 there already */
static uint16_t nearer(int x, int y, int col, int row, bool off, uint32_t tick) {
	if (off && row == y) {
		const int first = tick >> 6 & 1 ? 1 : -1;
		for (int k = 0; k < 2; ++k) {
			const int to = y + (k ? -first : first);
			if (stands(x, to) && !harm(x, to)) return to > y ? KEY_DOWN : KEY_UP;
		}
	}
	if (!off && row != y) {
		const int to = y + (row > y ? 1 : -1);
		if (stands(x, to)) return harm(x, to) ? 0 : row > y ? KEY_DOWN : KEY_UP;
	}
	const int want = column(col, tick);
	if (x > want && stands(x - 1, y)) return FORWARD;
	return x < want && stands(x + 1, y) ? BACK : 0;
}

/* which of his moves is next: each of those his version has in its turn, the barrier once at half his HP */
static int next_move(uint32_t he) {
	if (B.tier == 2 && !B.guarded && hook_read16(he + BN6_T1_HP) * 2u <= hook_read16(he + BN6_T1_MAX_HP)) { B.guarded = true; return GUARD; }
	const int move = B.turn++ % (B.tier + 1);
	/* (no second column taken while MegaMan has not his first back) */
	return move == GRAB && hook_read8(panel(FRONT - 1, 2) + BN6_PANEL_ALLIANCE) ? OWN_CHIP : move;
}

/* a chip into his empty hand, every so often: no blade for who stands where none reaches */
static void deal(uint32_t he, uint32_t hand, int col, uint32_t tick) {
	if (tick < B.deal) return;
	B.move = next_move(he);
	B.blade = B.move == OWN_CHIP ? B.w.style == RIVAL_SABER && col > 1 && (B.w.combo || (tick & 3)) : B.move == SECOND && B.w.style == RIVAL_SABER;
	const int chip = B.move == GUARD ? BN6_CHIP_BARR100 : B.move == GRAB ? BN6_CHIP_AREAGRAB : B.move == SECOND ? second[B.w.style][B.tier] : (B.blade ? blades : guns)[B.tier];
	const uint8_t *rec = chips_record(chip);
	if (!rec) return;
	hook_write8(hand + BN6_HAND_AT, 0);
	for (uint32_t i = 0; i < BN6_HAND_MAX; ++i) hook_write16(hand + BN6_HAND_CHIPS + 2 * i, i ? 0xFFFF : (uint16_t)chip);
	/* (a step's blade cuts no deeper than his other) */
	const uint8_t *cuts = B.move == SECOND && B.blade ? chips_record(blades[B.tier]) : rec;
	hook_write16(hand + BN6_HAND_POWERS, (uint16_t)get16((cuts ? cuts : rec) + BN6_CHIP_ATTACK_POWER));
	hook_write16(hand + BN6_HAND_BONUS, 0);
	B.deal = UINT32_MAX;
	B.dealt = tick;
	B.moves |= 1 << B.move;
}

static bool holds_chip(uint32_t hand) {
	const uint8_t at = hook_read8(hand + BN6_HAND_AT);
	return at < BN6_HAND_MAX && hook_read16(hand + BN6_HAND_CHIPS + 2u * at) != 0xFFFF;
}

/* an attack made: out of his row for a moment */
static void rest(uint32_t tick) {
	B.held = 0;
	B.taps = 1 + (int)(tick >> 5 & 1) + B.tier;
	B.rest = tick + wait(RESTS);
}

/* ---- a blade's warning ---- */

static void lit(int x, int y) { if (x > 0 && x <= 6 && y > 0 && y < 4) hook_write8(panel(x, y) + BN6_PANEL_LIT, 1); }

/* the panels his next blow reaches, as BN6's enemies light theirs (bn6_panels.h's BN6_REACH_*); what flies lights none */
static void light(int x, int y) {
	if (far_one()) {
		for (int dy = -1; dy <= 1; ++dy)
			if (!dy || B.blade) lit(x - REACHES, y + dy);
		return;
	}
	if (B.chip && !B.blade) {
		/* (a shell's, where it bursts: all around where MegaMan stood in his row as he took aim) */
		for (int i = 0; i < 9; ++i) lit(B.at + i % 3 - 1, y + i / 3 - 1);
		return;
	}
	const bool held = B.chip, life = held && B.w.held != CROSSMOD_HELD_COMBO, wide = B.blade && (held || B.tier == 0);
	const int deep = B.blade && !held && B.tier == 0 ? 1 : 2;
	for (int dx = 1; dx <= deep; ++dx)
		for (int dy = -1; dy <= 1; ++dy)
			if (!dy || (wide && (dx == 1 || life))) lit(x - dx, y + dy);
}

/* he stands with what he holds held, his panels blinking, and strikes whoever is there by then; struck himself, he has to begin again */
static uint16_t aims(int x, int y, bool ready, uint32_t tick) {
	const uint32_t t = tick - B.aim;
	const uint16_t holds = B.chip ? KEY_A : KEY_B;
	if (!ready) { B.aim = 0; return holds; }
	if (t < wait(AIMS)) {
		if (!(t / AIM_BLINK & 1)) light(x, y);
		return holds;
	}
	B.aim = 0;
	rest(tick);
	if ((!B.blade && !far_one()) || B.chip) { B.chip = false; return 0; }
	return KEY_A | KEY_B;
}

/* B's part: plain shots as he lines up, then held till it is charged and MegaMan is in his row (wherever, for an area's), and
 * let go for one iteration */
static uint16_t buster(bool lined, bool ready, uint32_t tick) {
	if (B.taps > 0 && lined && ready && tick >= B.tap) {
		--B.taps;
		B.tap = tick + TAPPED;
		B.held = 0;
		return 0;
	}
	if (B.held >= CHARGED && ready && (lined || B.w.style == RIVAL_AREA)) {
		if (B.w.slash) { B.aim = tick; return KEY_B; }
		rest(tick);
		return 0;
	}
	++B.held;
	return KEY_B;
}

/* his shield's keys: B let go, B and back at once, B let go and pressed again, which throws it */
static uint16_t shield(uint32_t tick) {
	const uint32_t t = tick - B.seq;
	B.held = 0;
	if (t >= SHIELD_ALL) { B.seq = 0; rest(tick); return 0; }
	return t < 2 ? 0 : t < SHIELD_UP ? KEY_B | BACK : t < SHIELD_UP + 3 ? BACK : KEY_B;
}

/* what a chip held does for him: his own alone, the others used as they are */
static CrossmodHeld holds_for(void) { return B.move == OWN_CHIP ? B.w.held : CROSSMOD_HELD_NONE; }

/* whether the chip in his hand charges for him, and is not charged yet: A stays down */
static bool charging(uint32_t he) {
	const CrossmodHeld h = holds_for();
	if (h == CROSSMOD_HELD_NONE || (B.blade ? h == CROSSMOD_HELD_ROLLING : h == CROSSMOD_HELD_COMBO)) return false;
	return hook_read8(hook_read32(he + BN6_T1_AI_DATA) + BN6_AI_CHARGE) < 2;
}

/* whether what he has in hand warns first: a blade, or a shell that bursts over more than its row */
static bool warns(void) { return far_one() || ((B.blade || holds_for() == CROSSMOD_HELD_CHIPS) && (holds_for() == CROSSMOD_HELD_NONE || B.chip)); }

/* A's part with a chip in hand: held till it is charged, where his do, and till MegaMan, in column `col`, is where it reaches */
static uint16_t chip(uint32_t he, int col, bool lined, bool ready, uint32_t tick) {
	const bool held = holds_for() != CROSSMOD_HELD_NONE;
	if (B.move == GRAB || B.move == GUARD) lined = true;   /* (wherever MegaMan is) */
	if (ready && lined && !charging(he)) {
		if (warns()) { B.aim = tick; B.at = col; return held ? KEY_A : KEY_B; }
		rest(tick);
		if (!held || B.chip) { B.chip = false; return held ? 0 : KEY_A | KEY_B; }   /* (let go; B, held so far, would shoot if it were) */
	}
	if (!held) return buster(lined && !B.blade, ready, tick);
	B.chip = true;
	B.held = 0;
	return KEY_A;
}

/* his attack's keys where he stands, MegaMan `off` columns from him in `col`, `lined` up in his row, a step being taken or `still` */
static uint16_t acts(uint32_t he, int off, int col, bool lined, bool ready, bool still, bool has, uint32_t tick) {
	/* (never with a chip held: A let go would use it there and then) */
	if (B.seq || (B.w.shield && !B.chip && lined && ready && tick >= B.shield)) {
		if (!B.seq) { B.seq = tick; B.shield = tick + wait(SHIELD_EACH); }
		return shield(tick);
	}
	if (!has) return buster(lined, ready && still, tick);
	const bool reaches = far_one() ? off == REACHES : !B.blade || off <= 2;
	return chip(he, col, lined && (reaches || tick - B.dealt > GIVES_UP), ready && still, tick);
}

uint16_t rival_brain(uint32_t he, uint32_t hand, uint32_t tick) {
	const uint32_t foe = hook_read32(BN6_BATTLE_PLAYERS);
	const int x = hook_read8(he + BN6_T1_PANEL_X), y = hook_read8(he + BN6_T1_PANEL_Y);
	const int col = foe ? hook_read8(foe + BN6_T1_PANEL_X) : 0, row = foe ? hook_read8(foe + BN6_T1_PANEL_Y) : 0;
	const bool ready = hook_read8(he + BN6_T1_ACTION) == BN6_MEGAMAN_READY;
	uint16_t keys = tick < B.until ? B.step : 0;
	const bool has = holds_chip(hand);
	if (!has) {
		if (B.deal == UINT32_MAX) { B.deal = tick + wait(DEAL_EACH); B.blade = false; B.move = OWN_CHIP; }
		deal(he, hand, col, tick);
	}
	if (!row) return keys;
	if (B.aim) return aims(x, y, ready, tick);
	if (!keys && tick >= B.next && ready) {
		uint16_t key = harm(x, y) ? away(x, y, tick) : 0;
		if (key) return step_to(tick, key, DODGE_GAP) | (B.chip ? KEY_A : KEY_B);
		if ((key = nearer(x, y, col, row, tick < B.rest || (B.w.style == RIVAL_AREA && !has), tick))) keys = step_to(tick, key, STEP_GAP);
	}
	const uint16_t does = acts(he, x - col, col, !keys && row == y, ready, !keys, has, tick);
	return B.seq ? does : keys | does;   /* (no step while his shield is out: its keys are its own) */
}

bool rival_brain_aims(void) { return B.aim != 0; }

int rival_brain_moves(void) { return B.moves; }
