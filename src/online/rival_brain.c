/* rival_brain.h: he lines up with the other, fires, holds a charge for the moment he is before him, uses the chip he was dealt
 * where it reaches, steps away for a moment after each, and off a panel about to be struck, all at a person's pace */
#include "rival_brain.h"

#include <stdlib.h>
#include <string.h>

#include "bn6.h"
#include "bn6_chips.h"
#include "bn6_forms.h"
#include "bn6_link.h"
#include "bn6_panels.h"
#include "boss_brain.h"
#include "bytes.h"
#include "chips.h"
#include "crossmod_chips.h"
#include "crossmod_strike.h"
#include "emu.h"
#include "hook.h"
#include "rival_moves.h"

#define ACTORS     32
#define FORWARD    KEY_RIGHT   /* (each side's player has the keys as he sees them: right towards the other) */
#define BACK       KEY_LEFT
#define CHARGED    110   /* iterations B is held for BN6's own charged shot */
#define PRESSED    3     /* ... and a step's key is */
#define STEP_GAP   38    /* from one step to the next, */
#define DODGE_GAP  26    /* ... the same out of harm's way, */
#define DEAL_FIRST 180   /* ... his first chip dealt, */
#define DEAL_EACH  300   /* ... and the next after one is used */
#define GIVES_UP   110   /* ... and a blade nobody came within reach of is swung for the next */
#define BUSY       60    /* ... and as long as he lets an attack go on by holding its key: a hack's MegaMan fires for as long as B is */
#define TAPPED     26    /* ... B let go and pressed again for a plain shot, one to three of them as he lines up */
#define RESTS      90    /* ... and he keeps out of the other's row after an attack */
#define SHIELD_EACH 300  /* his shield out again so long after, where he has one: BN6's B and back, */
#define SHIELD_UP  14    /* ... up so long before B throws it, */
#define SHIELD_ALL 22    /* ... and all of its keys */
#define AIMS       30    /* a blade's panels lit before he swings, as BN6's own swordsmen's are in their wind-up, */
#define AIM_BLINK  4     /* ... so long on and so long off */
#define IDLE       40    /* an encounter that does not say how long it stands */
#define FRONT      4     /* his side's first column, counted from the other's last */

/* What he does with a chip: rival_moves.h's kinds his version has, the one he holds for his mod's own attack where it has one,
 * and as SP AreaGrab too and, once, a barrier as his HP is half gone (docs/game/meta/custom-crosses.md, Met in a run) */
enum { HELD_CHIP = RIVAL_KINDS, GRAB, GUARD };
static const RivalMove held_blade = { BN6_CHIP_WIDESWRD, REACH_NEAR, 2, BESIDE_FIRST, 60 }, held_gun = { BN6_CHIP_CANNON, REACH_ROW, 0, BESIDE_NONE, 40 },
	/* (by a mod's own charge's element, BN6_CHIP_ELEMENT's; a blade he steps up with reaches all of his row) */
	held_by[] = { { 20, REACH_ROW, 0, BESIDE_NONE, 50 }, { 24, REACH_ROW, 0, BESIDE_NONE, 30 }, { 30, REACH_ROW, 0, BESIDE_NONE, 40 }, { 64, REACH_ROW, 0, BESIDE_NONE, 30 }, { 0 },
		{ BN6_CHIP_WIDESWRD, REACH_ROW, 0, BESIDE_NONE, 60 }, { 0 }, { 0 }, { 4, REACH_ROW, 0, BESIDE_NONE, 30 }, { 50, REACH_ROW, 0, BESIDE_NONE, 40 }, { BN6_CHIP_CANNON, REACH_ROW, 0, BESIDE_NONE, 40 } },
	grab = { BN6_CHIP_AREAGRAB, REACH_ANY, 0, BESIDE_NONE, 10 }, guard = { BN6_CHIP_BARR100, REACH_ANY, 0, BESIDE_NONE, 0 };
static const uint8_t quicker[3] = { 0, 20, 40 };   /* percent off all his waits, */
static const uint8_t harder[3] = { 100, 140, 180 };   /* ... and of his chips' power */

static struct {
	uint32_t held, next, deal, dealt, aim;
	uint16_t step;
	uint32_t until, rest, tap, shield, seq;
	int busy, taps, tier, at, turn, moves;
	const RivalMove *move;   /* what the chip in his hand is, NULL none */
	bool chip, guarded, holds;   /* A held down; his barrier had; the chip one he holds */
	RivalWay w;
} B;

RivalWay rival_way(CrossmodCharged c, CrossmodHeld held, uint8_t element, uint32_t who, int side, int tier, bool shield, bool combo) {
	const CrossmodStrike *s = crossmod_strike(c);
	const int charge = s ? s->charge - s->less * 2 + 6 : CHARGED;
	return (RivalWay){ .side = side, .tier = tier, .element = element, .who = who, .slash = c == CROSSMOD_SLASH, .shield = shield, .combo = combo, .held = held,
		.charge = charge < 30 ? 30 : charge,
		.reach = !s ? 0 : s->act == STRIKE_COLUMN ? 2 : s->act == STRIKE_REACHES || s->act == STRIKE_JET ? STRIKE_PANELS : 0,
		.style = c == CROSSMOD_SLASH || combo ? RIVAL_SABER : c == CROSSMOD_BUBBLER || c == CROSSMOD_WAVE || c == CROSSMOD_ROLLING ? RIVAL_AREA : RIVAL_GUN };
}

void rival_way_more(RivalWay *way, CrossmodHolding holds, CrossmodSpecial special, CrossmodCharged on_left) {
	const CrossmodStrike *s = special == CROSSMOD_OWN_SPECIAL ? crossmod_strike(on_left) : NULL;
	way->holds = holds;
	way->special = special != CROSSMOD_NO_SPECIAL && !way->shield;
	way->again = s && s->wait > SHIELD_EACH ? s->wait : SHIELD_EACH;
}

void rival_way_boss(RivalWay *way, const uint8_t moves[CROSSMOD_BOSS], int n, int idle) {
	const int has = CROSSMOD_BOSS_PLAIN + RIVAL_EACH * way->tier;
	way->nmoves = n;
	memcpy(way->moves, moves, sizeof way->moves);
	way->idle = idle > 0 ? idle : IDLE;
	/* (kept by their places, which the kit knows them by: those of a later version 0) */
	for (int i = has; i < n - 1; ++i) way->moves[i] = 0;
}

void rival_brain_begin(const RivalWay *way) {
	boss_brain_begin(way);
	B = (__typeof__(B)){ .deal = DEAL_FIRST, .shield = SHIELD_EACH, .w = *way, .tier = way->tier < 0 ? 0 : way->tier > 2 ? 2 : way->tier };
}

/* (columns are counted towards him from behind the other, 1 to 6, whichever side he is on) */
static int column_of(int x) { return B.w.side ? x : 7 - x; }
static uint32_t panel(int x, int y) { return BN6_FIELD_PANELS + (uint32_t)(y * BN6_FIELD_COLUMNS + column_of(x)) * BN6_PANEL_SIZE; }

static bool stands(int x, int y) {
	if (x < 1 || x > 6 || y < 1 || y > 3) return false;
	/* (beside MegaMan: not where he is) */
	const uint32_t p = panel(x, y), lead = B.w.side ? 0 : hook_read32(BN6_BATTLE_PLAYERS);
	if (lead && hook_read8(lead + BN6_T1_PANEL_X) == column_of(x) && hook_read8(lead + BN6_T1_PANEL_Y) == y) return false;
	return hook_read8(p + BN6_PANEL_ALLIANCE) == B.w.side && hook_read8(p + BN6_PANEL_TYPE) > BN6_PANEL_HOLE;
}

static bool struck(int x, int y) { return hook_read32(panel(x, y) + BN6_PANEL_FLAGS) & BN6_PANEL_STRUCK; }

/* harm on its way to (x, y): the panel struck now, or the one before it on the other's side */
static bool harm(int x, int y) { return struck(x, y) || (x > 1 && struck(x - 1, y)); }

/* whom he is after: MegaMan, or the foe nearest his row; 0 nobody */
static uint32_t other(int y) {
	if (B.w.side) return hook_read32(BN6_BATTLE_PLAYERS);
	uint32_t best = 0;
	int least = 4;
	for (uint32_t i = 0; i < ACTORS; ++i) {
		const uint32_t o = BN6_T1_OBJECTS + i * BN6_T1_SIZE;
		if (!(hook_read8(o) & 1) || hook_read8(o + BN6_T1_ALLIANCE) != 1 || !hook_read16(o + BN6_T1_HP)) continue;
		const int row = hook_read8(o + BN6_T1_PANEL_Y), far = abs(row - y);
		if (row >= 1 && row <= 3 && far < least) { least = far; best = o; }
	}
	return best;
}

/* the chip he is dealt to hold */
static const RivalMove *to_hold(void) {
	const unsigned e = B.w.holds.element;
	if (B.w.held == CROSSMOD_HELD_ELEMENT && e < sizeof held_by / sizeof *held_by && held_by[e].chip) return &held_by[e];
	return B.w.combo ? &held_blade : &held_gun;
}
static bool steps_up(void) { return B.w.held == CROSSMOD_HELD_ELEMENT && crossmod_hold(B.w.holds.row) && crossmod_hold(B.w.holds.row)->steps; }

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

/* how far ahead what he is about to do lands: 0 his whole row, and less than it will do but for a REACH_AT */
static int lands(bool has) {
	if (has && B.move) return B.move->reach == REACH_NEAR || B.move->reach == REACH_AT ? B.move->far : 0;
	return has ? 0 : B.w.reach;
}

/* the column he means to stand in, `far` from the other in `col` for what lands there; the front with a blade in hand, or for a
 * saber's rush; the back for a shot over an area */
static int column(int col, int far, uint32_t tick) {
	if (far) return col + far > 6 ? 6 : col + far < FRONT ? FRONT : col + far;
	const int beat = (int)(tick >> 8 & 1);
	return B.w.style == RIVAL_SABER ? FRONT + beat : B.w.style == RIVAL_AREA ? FRONT + 2 - beat : FRONT + 1 + beat;
}

/* towards where he means to be: the other's row, another than it while he rests (`off`), and his column; 0 there already */
static uint16_t nearer(int x, int y, int col, int row, int far, bool off, uint32_t tick) {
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
	const int want = column(col, far, tick);
	if (x > want && stands(x - 1, y)) return FORWARD;
	return x < want && stands(x + 1, y) ? BACK : 0;
}

/* which of his moves is next: each of those his version has in its turn, the barrier once at half his HP */
static int next_move(uint32_t he) {
	if (B.tier == 2 && !B.guarded && hook_read16(he + BN6_T1_HP) * 2u <= hook_read16(he + BN6_T1_MAX_HP)) { B.guarded = true; return GUARD; }
	/* (beside MegaMan he takes no panels: the field is the player's to shape, and time does not stop for it) */
	const int kinds = RIVAL_EACH * (B.tier + 1), own = B.w.held != CROSSMOD_HELD_NONE, all = kinds + own + (B.tier == 2 && B.w.side);
	/* (the newest first, so that a short fight has them too) */
	int k = kinds - 1 - B.turn++ % all;
	if (k >= 0) return k;
	if (own && k == -1) return HELD_CHIP;
	/* (no second column taken while MegaMan has not his first back) */
	return hook_read8(panel(FRONT - 1, 2) + BN6_PANEL_ALLIANCE) == B.w.side ? 0 : GRAB;
}

/* a chip into his empty hand, every so often */
static void deal(uint32_t he, uint32_t hand, uint32_t tick) {
	if (tick < B.deal) return;
	const int k = next_move(he);
	B.holds = k == HELD_CHIP;
	B.move = k == GUARD ? &guard : k == GRAB ? &grab : B.holds ? to_hold() : rival_move(B.w.element, B.w.style == RIVAL_SABER, B.w.who, k);
	const uint8_t *rec = B.move ? chips_record(B.move->chip) : NULL;
	if (!rec) return;
	hook_write8(hand + BN6_HAND_AT, 0);
	for (uint32_t i = 0; i < BN6_HAND_MAX; ++i) hook_write16(hand + BN6_HAND_CHIPS + 2 * i, i ? 0xFFFF : B.move->chip);
	const int power = get16(rec + BN6_CHIP_ATTACK_POWER), most = B.move->power * harder[B.tier] / 100;
	hook_write16(hand + BN6_HAND_POWERS, (uint16_t)(power < most ? power : most));
	hook_write16(hand + BN6_HAND_BONUS, 0);
	B.deal = UINT32_MAX;
	B.dealt = tick;
	B.moves |= 1 << k;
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
	if (B.holds && !B.w.combo) {
		/* (a shell's, where it bursts: all around where the other stood in his row as he took aim) */
		for (int i = 0; i < 9; ++i) if (!steps_up() || i % 3 == 1) lit(B.at + i % 3 - 1, y + i / 3 - 1);
		return;
	}
	/* (none in his hand: his charged slash) */
	const bool at = B.move && B.move->reach == REACH_AT;
	const int far = B.move ? B.move->far : 2, beside = B.move ? B.move->beside : BESIDE_NONE, rows = beside == BESIDE_NONE ? 0 : beside == BESIDE_LAST ? far : 1;
	for (int dx = at ? far : 1; dx <= far; ++dx)
		for (int dy = -1; dy <= 1; ++dy)
			if (!dy || dx == rows) lit(x - dx, y + dy);
}

/* he stands with what he holds held, his panels blinking, and strikes whoever is there by then; struck himself, he has to begin again */
static uint16_t aims(int x, int y, bool ready, uint32_t tick) {
	const uint32_t t = tick - B.aim;
	const uint16_t holds = B.chip ? KEY_A : KEY_B;
	if (!ready) { B.aim = 0; return holds; }
	if (t < wait(AIMS)) {
		if (!(t / AIM_BLINK & 1) && B.w.side) light(x, y);   /* (who fights beside MegaMan warns nobody) */
		return holds;
	}
	B.aim = 0;
	rest(tick);
	if (!B.move || B.chip) { B.chip = false; return 0; }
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
	if (B.held >= (uint32_t)B.w.charge && ready && (lined || B.w.style == RIVAL_AREA)) {
		if (B.w.slash) { B.aim = tick; return KEY_B; }
		rest(tick);
		return 0;
	}
	++B.held;
	return KEY_B;
}

/* his shield's keys, or his special's, which are but the first: B let go, B and back at once, B let go and pressed again, which throws it */
static uint16_t shield(uint32_t tick) {
	const uint32_t t = tick - B.seq;
	B.held = 0;
	if (t >= (B.w.special ? SHIELD_UP : SHIELD_ALL)) { B.seq = 0; rest(tick); return 0; }
	return t < 2 ? 0 : t < SHIELD_UP ? KEY_B | BACK : t < SHIELD_UP + 3 ? BACK : KEY_B;
}

/* whether the chip in his hand charges for him, and is not charged yet: A stays down */
static bool charging(uint32_t he) { return B.holds && hook_read8(hook_read32(he + BN6_T1_AI_DATA) + BN6_AI_CHARGE) < 2; }

/* whether what he has in hand warns first: a blade, a bomb, or a shell that bursts over more than its row */
static bool warns(void) { return B.holds ? B.w.combo || B.w.held == CROSSMOD_HELD_CHIPS || steps_up() : B.move->reach == REACH_NEAR || B.move->reach == REACH_AT; }

/* A's part with a chip in hand: held till it is charged, where his do, and till the other, in column `col`, is where it reaches */
static uint16_t chip(uint32_t he, int col, bool lined, bool ready, uint32_t tick) {
	if (B.move->reach == REACH_ANY) lined = true;
	if (ready && lined && !charging(he)) {
		if (warns()) { B.aim = tick; B.at = col; return B.holds ? KEY_A : KEY_B; }
		rest(tick);
		if (!B.holds || B.chip) { B.chip = false; return B.holds ? 0 : KEY_A | KEY_B; }   /* (let go; B, held so far, would shoot if it were) */
	}
	if (!B.holds) return buster(false, ready, tick);
	B.chip = true;
	B.held = 0;
	return KEY_A;
}

/* his attack's keys where he stands, the other `off` columns from him in `col`, `lined` up in his row, a step being taken or `still` */
static uint16_t acts(uint32_t he, int off, int col, bool lined, bool ready, bool still, bool has, uint32_t tick) {
	/* (never with a chip held: A let go would use it there and then) */
	if (B.seq || ((B.w.shield || B.w.special) && !B.chip && lined && ready && tick >= B.shield)) {
		if (!B.seq) { B.seq = tick; B.shield = tick + wait(SHIELD_EACH > B.w.again ? SHIELD_EACH : B.w.again); }
		return shield(tick);
	}
	const int far = lands(has);
	const bool at = has && B.move && B.move->reach == REACH_AT, reaches = !far || (at ? off == far : off <= far);
	if (!has || !B.move) return buster(lined && (reaches || B.taps > 0), ready && still, tick);
	return chip(he, col, (lined && reaches) || tick - B.dealt > GIVES_UP, ready && still, tick);
}

/* a step more of his way, off a panel about to be struck first: what he holds goes on through that one alone */
static uint16_t walks(int x, int y, int col, int row, bool has, uint32_t tick) {
	uint16_t key = harm(x, y) ? away(x, y, tick) : 0;
	if (key) return step_to(tick, key, DODGE_GAP) | (B.chip ? KEY_A : KEY_B);
	key = nearer(x, y, col, row, lands(has), tick < B.rest || (B.w.style == RIVAL_AREA && !has), tick);
	return key ? step_to(tick, key, STEP_GAP) : 0;
}

uint16_t rival_brain(uint32_t he, uint32_t hand, uint32_t tick) {
	if (B.w.nmoves) return boss_brain(he, tick);
	const int x = column_of(hook_read8(he + BN6_T1_PANEL_X)), y = hook_read8(he + BN6_T1_PANEL_Y);
	const uint32_t foe = other(y);
	const int col = foe ? column_of(hook_read8(foe + BN6_T1_PANEL_X)) : 0, row = foe ? hook_read8(foe + BN6_T1_PANEL_Y) : 0;
	const bool ready = hook_read8(he + BN6_T1_ACTION) == BN6_MEGAMAN_READY;
	uint16_t keys = tick < B.until ? B.step : 0;
	const bool has = holds_chip(hand);
	if (!has && !B.aim) {
		if (B.deal == UINT32_MAX) { B.deal = tick + wait(DEAL_EACH); B.move = NULL; B.holds = B.chip = false; }
		deal(he, hand, tick);
	}
	if (!row) return keys;
	B.busy = ready ? 0 : B.busy + 1;
	if (B.busy > BUSY && !B.aim && !B.seq && !B.chip) { B.held = 0; return keys; }
	if (B.aim) return aims(x, y, ready, tick);
	if (!keys && tick >= B.next && ready) {
		keys = walks(x, y, col, row, has, tick);
		if (keys & (KEY_A | KEY_B)) return keys;
	}
	const uint16_t does = acts(he, x - col, col, !keys && row == y, ready, !keys, has, tick);
	return B.seq ? does : keys | does;   /* (no step while his shield is out: its keys are its own) */
}

bool rival_brain_aims(void) { return B.aim != 0; }

int rival_brain_moves(void) { return B.w.nmoves ? boss_brain_moves() : B.moves; }
