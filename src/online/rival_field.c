/* rival_field.h. The battle's list with him in its first enemy's place, his
 * NaviStats and hand side 1's, his keys where BN6 takes a link player's. */
#include "rival_field.h"

#include <string.h>

#include "bn6.h"
#include "bn6_battle_loop.h"
#include "bn6_forms.h"
#include "bn6_link.h"
#include "buddy_field.h"
#include "crossmod_install.h"
#include "custom_hero.h"
#include "emu.h"
#include "free_space.h"
#include "hook.h"
#include "hook_pair.h"
#include "navi_traits.h"
#include "rival_brain.h"
#include "text.h"

#define LIST_MOST ((RAM_TEAM_END - RAM_TEAM) / BN6_ENTITY_SIZE)
#define STATS     (BN6_BATTLE_NAVI + BN6_BATTLE_NAVI_SIZE)   /* side 1's, */
#define HAND      (BN6_BATTLE_HAND + BN6_HAND_SIZE)          /* ... its hand, */
#define KEYS      (BN6_BATTLE_KEYS + BN6_BATTLE_KEYS_STEP + 2)   /* ... and its keys held */
#define PLAYER    (BN6_BATTLE_PLAYERS + BN6_BATTLE_PLAYER_STEP)  /* ... and its player's object */
#define ATTACK_MOST 5                                        /* a Navi's Attack */

static struct { uint32_t id; int hp, attack; RivalWay way; HeroRival is; uint32_t archive; } who;
static bool in;          /* his battle is on, he spawned */
static uint32_t tick;
static bool called;      /* his name is the next written on the Custom screen */

/* his record MegaMan's with nothing of the NaviCust's, no form, his own buster and HP; his hand empty */
static void record(void) {
	static const uint8_t none[] = { BN6_NS_BARRIER, BN6_NS_FLOAT_SHOE, BN6_NS_AIR_SHOE, BN6_NS_UNDER_SHIRT, BN6_NS_SUPER_ARMOR, BN6_NS_START_FORM, BN6_NS_BEAST_TURNS,
		BN6_NS_PROCESS_BUG, BN6_NS_PANEL_BUG, BN6_NS_PANEL_CHANGE, BN6_NS_BUSTER_BUG, BN6_NS_BUSTER_LEVEL, BN6_NS_HP_BUG, BN6_NS_EMOTION_BUG, BN6_NAVI_FORM, BN6_NS_NAVI };
	for (uint32_t i = 0; i < BN6_BATTLE_NAVI_SIZE; ++i) hook_write8(STATS + i, hook_read8(BN6_BATTLE_NAVI + i));
	for (unsigned i = 0; i < sizeof none; ++i) hook_write8(STATS + none[i], 0);
	hook_write8(STATS + BN6_NS_LEFT, 0xFF);
	hook_write8(STATS + BN6_NS_CHARGED, 1);
	hook_write8(STATS + BN6_NS_CHIPS, 0xFF);
	hook_write8(STATS + BN6_NS_ATTACK, (uint8_t)(who.attack - 1));
	hook_write8(STATS + BN6_NS_SPEED, 1);
	hook_write8(STATS + BN6_NS_CHARGE, 2);
	hook_write16(STATS + BN6_NS_BASE_HP, (uint16_t)who.hp);
	hook_write16(STATS + BN6_NS_CUR_HP, (uint16_t)who.hp);
	hook_write16(STATS + BN6_NS_MAX_HP, (uint16_t)who.hp);
	navi_traits_foe_stats(STATS);
	for (uint32_t i = 0; i < BN6_HAND_SIZE; ++i) hook_write8(HAND + i, i >= BN6_HAND_CHIPS && i < BN6_HAND_POWERS ? 0xFF : 0);
}

static HookAct spawn(HookRegs *r, void *user) {
	(void)user;
	if (!who.id || in || hook_read8(r->r[0]) != BN6_ENTITY_MEGAMAN) return HOOK_CONTINUE;
	const uint32_t at = r->r[0];
	bool put = false;
	uint32_t i = 0;
	for (; i < LIST_MOST - 1 && hook_read8(at + i * BN6_ENTITY_SIZE) != BN6_ENTITY_END; ++i) {
		const uint32_t from = at + i * BN6_ENTITY_SIZE, to = RAM_TEAM + i * BN6_ENTITY_SIZE;
		const uint8_t kind = hook_read8(from);
		const bool him = !put && kind & 1;
		hook_write8(to, him ? BN6_ENTITY_MEGAMAN | 1 : kind);
		hook_write8(to + BN6_ENTITY_PANEL, hook_read8(from + BN6_ENTITY_PANEL));
		hook_write16(to + BN6_ENTITY_ID, him ? 0 : hook_read16(from + BN6_ENTITY_ID));
		put |= him;
	}
	if (!put) return HOOK_CONTINUE;
	hook_write32(RAM_TEAM + i * BN6_ENTITY_SIZE, BN6_ENTITY_END);
	r->r[0] = RAM_TEAM;
	in = true;
	tick = 0;
	record();
	rival_brain_begin(&who.way);
	return HOOK_CONTINUE;
}

/* (r0 the side whose keys BN6 is about to take) */
static HookAct keys(HookRegs *r, void *user) {
	(void)user;
	if (!in || r->r[0] != 1) return HOOK_CONTINUE;
	const uint32_t he = hook_read32(PLAYER);
	hook_write16(KEYS, (uint16_t)(BN6_KEYS_VALID | (he && hook_read16(he + BN6_T1_HP) ? rival_brain(he, HAND, ++tick) : 0)));
	return HOOK_CONTINUE;
}

/* (r5 a player setting himself up, his HP about to be read from his side's NaviStats, which BN6 has cleared since where no
 * other player is: his written again) */
static HookAct set_up(HookRegs *r, void *user) {
	(void)user;
	if (in && hook_read8(r->r[5] + BN6_T1_ALLIANCE) == 1) record();
	return HOOK_CONTINUE;
}

/* (he is none of the battle's enemies, whose names it writes: his own, and alone) */
static HookAct plates(HookRegs *r, void *user) {
	(void)user;
	if (in) { hook_write16(r->r[4], 1); r->r[0] = 1; called = true; }
	return HOOK_CONTINUE;
}

static HookAct plate(HookRegs *r, void *user) {
	(void)user;
	if (in && called) { r->r[0] = who.archive; r->r[1] = 0; }
	called = false;
	return HOOK_CONTINUE;
}

/* (what an enemy uses is seen, never named) */
static HookAct unnamed(HookRegs *r, void *user) {
	(void)r, (void)user;
	return in ? HOOK_RETURN : HOOK_CONTINUE;
}

/* (... nor as it stops time: r0 BN6_BANNER_SIDE_1 then) */
static HookAct banner(HookRegs *r, void *user) {
	(void)user;
	return in && r->r[0] == BN6_BANNER_SIDE_1 ? HOOK_RETURN : HOOK_CONTINUE;
}

static bool hooks(void) {
	static int done;   /* (0 not tried, 1 in, -1 refused) */
	if (!done) emu_sync();
	if (!done) done = hook_pair(hook_main(), BN6_SPAWN_ENTITIES, spawn, NULL) && hook_pair(hook_main(), BN6_KEY_COPY, keys, NULL) && emu_hook(BN6_PLAYER_HP, set_up, NULL) &&
		emu_hook(BN6_NAME_PLATES, plates, NULL) && emu_hook(BN6_NAME_PLATE_READ, plate, NULL) &&
		emu_hook(BN6_OPPONENT_CHIP, unnamed, NULL) && emu_hook(BN6_BANNER, banner, NULL) ? 1 : -1;
	return done > 0;
}

bool rival_field_next(uint32_t id, int hp, int tier) {
	rival_field_over();
	if (!id || hp <= 0 || !hooks() || !custom_hero_rival(id, tier, hp, &who.is)) return false;
	uint8_t letters[CROSSMOD_RIVAL_CALLED + 4];
	char name[CROSSMOD_RIVAL_CALLED + 1];
	/* (as many as the Custom screen has room for, a longer one's spaces left out first) */
	const bool close = strlen(who.is.name) > CROSSMOD_RIVAL_CALLED;
	size_t n = 0;
	for (const char *s = who.is.name; *s && n < sizeof name - 1; ++s)
		if (!close || *s != ' ') name[n++] = *s;
	name[n] = 0;
	if (tier && n + 2 <= CROSSMOD_RIVAL_CALLED) snprintf(name + n, sizeof name - n, "%s", tier == 1 ? "EX" : "SP");
	who.archive = crossmod_rival_name(letters, ta_encode(name, letters, sizeof letters));
	who.hp = who.is.rank.hp > hp ? who.is.rank.hp : hp;   /* (an encounter's rank has at least its own) */
	/* (an encounter's moves come to what its rank's hits do) */
	const int own = who.is.nmoves ? who.is.rank.hit / CROSSMOD_BOSS_RATE : 0;
	who.attack = own > 0 ? own < ATTACK_MOST ? own : ATTACK_MOST : 1 + 2 * tier;
	/* (all his mod has from his plain version on) */
	who.way = rival_way(who.is.charged, who.is.held, who.is.element, id, 1, tier, crossmod_rival_shields(), crossmod_rival_combo());
	rival_way_more(&who.way, who.is.holds, who.is.special, (CrossmodCharged)who.is.moves[CROSSMOD_ON_LEFT]);
	rival_way_boss(&who.way, who.is.moves, who.is.nmoves, who.is.rank.idle);
	navi_traits_foe_set(&who.is.traits);
	who.id = id;
	return true;
}

bool rival_field_on(void) { return who.id != 0; }

void rival_field_over(void) {
	if (!who.id) return;
	who.id = 0;
	in = false;
	navi_traits_foe_set(NULL);
	custom_hero_rival(0, 0, 0, NULL);
	buddy_field_dress();
}

void rival_field_describe(FILE *f) {
	const uint32_t he = in ? emu_read32(PLAYER) : 0;
	if (he) fprintf(f, "rivalnavi %s hp %d @%d,%d%s\n", who.is.name, emu_read16(he + BN6_T1_HP), emu_read8(he + BN6_T1_PANEL_X), emu_read8(he + BN6_T1_PANEL_Y), rival_brain_aims() ? " aims" : "");
	if (he) fprintf(f, "rivalkit tier %d shield %d special %d combo %d held %d moves %d element %d\n", who.way.tier, who.way.shield, who.way.special, who.way.combo, who.way.held, rival_brain_moves(), who.way.element);
}
