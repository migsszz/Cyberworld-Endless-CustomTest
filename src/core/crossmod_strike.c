/* crossmod_strike.h */
#include "crossmod_strike.h"

#include <string.h>

static const CrossmodStrike strikes[] = {
	[CROSSMOD_TORNADO - CROSSMOD_TORNADO] = { .name = "Tornado", .how = "HOLD: PUSHES", .word = "create_tornado", .pose = "THROW", .flies = "NADO",
		.act = STRIKE_FLIES, .element = STRIKE_WIND, .base = 5, .rate = 5, .charge = 90, .less = 5, .at = 4, .ends = 26, .each = 10, .push = true },
	[CROSSMOD_SPARK - CROSSMOD_TORNADO] = { .name = "Spark Arm", .how = "HOLD: 3 ROWS", .word = "sparkarm", .pose = "SPARK_ARM_START", .held = "SPARK_ARM_LOOP", .stays = "SPARK_ARM_ATTACK_LOOP",
		.act = STRIKE_COLUMN, .element = 3, .base = 20, .rate = 20, .charge = 70, .less = 5, .at = 14, .hold = 16, .ends = 46, .each = 24 },
	[CROSSMOD_PLANET - CROSSMOD_TORNADO] = { .name = "Seek Planet", .how = "HOLD: SEEKS FOE", .word = "SeekPlanet", .pose = "ENERGY_BALL", .flies = "ENERGY_BALL",
		.act = STRIKE_SEEKS, .element = 4, .base = 20, .rate = 20, .charge = 85, .less = 5, .at = 18, .ends = 48, .each = 9 },
	[CROSSMOD_PRESS - CROSSMOD_TORNADO] = { .name = "Junk Press", .how = "HOLD: 3 AHEAD", .word = "CHARACTER_JUNK_PRESS", .pose = "JUNK_PRESS", .pictures = 6,
		.act = STRIKE_REACHES, .element = STRIKE_BREAK, .base = 40, .rate = 20, .charge = 95, .less = 5, .at = 5, .ends = 36, .each = 3 },
	[CROSSMOD_FIST - CROSSMOD_TORNADO] = { .name = "Metal Fist", .how = "HOLD: AT A FOE", .word = "METAL_FIST_COMPLETE", .pose = "METAL_FIST_COMPLETE",
		.act = STRIKE_STEPS, .element = STRIKE_BREAK, .base = 90, .rate = 20, .charge = 120, .less = 10, .at = 24, .ends = 48 },
	[CROSSMOD_FIRELINE - CROSSMOD_TORNADO] = { .name = "Fire Arm", .how = "HOLD: FULL ROW", .word = "CHARACTER_SPECIAL_LOOP", .pose = "SPECIAL", .held = "SPECIAL_LOOP",
		.act = STRIKE_FLAMES, .element = 1, .base = 15, .rate = 25, .charge = 90, .less = 5, .at = 12, .hold = 12, .ends = 72 },
	[CROSSMOD_BURNER - CROSSMOD_TORNADO] = { .name = "Strike Burner", .how = "HOLD: 3 AHEAD", .word = "BURNER_ARM_LOOP", .pose = "BURNER_ARM_START", .held = "BURNER_ARM_LOOP", .stays = "ARM_FLAME",
		.act = STRIKE_JET, .element = 1, .base = 30, .rate = 20, .charge = 95, .less = 5, .at = 12, .hold = 12, .ends = 62, .each = 45 },
	[CROSSMOD_FIREBALL - CROSSMOD_TORNADO] = { .name = "Hadouken", .how = "HOLD", .word = "HADOUKEN", .pose = "HADOUKEN", .flies = "FIREBALL", .up = 32,
		.act = STRIKE_FLIES, .element = 1, .base = 20, .rate = 20, .charge = 75, .less = 5, .at = 12, .ends = 36, .each = 6 },
	[CROSSMOD_MAGICIAN - CROSSMOD_TORNADO] = { .name = "Magician Girl", .how = "HOLD: HER SPELL", .word = "DMG_SPELL", .pose = "CARD_SUMMON", .flies = "DMG_SPELL", .stays = "DMG_CHARGE", .up = 18,
		.act = STRIKE_FLIES, .base = 30, .rate = 15, .charge = 70, .less = 5, .at = 34, .ends = 56, .each = 6 },
	[CROSSMOD_BIKE - CROSSMOD_TORNADO] = { .name = "Casket Bike", .how = "HOLD: RIDES ROW", .word = "BIKE_LOOP", .pose = "BIKE_LOOP", .held = "BIKE_LOOP",
		.act = STRIKE_RIDES, .element = STRIKE_BREAK, .base = 100, .rate = 10, .charge = 120, .less = 10, .at = 10, .hold = 1, .ends = 12 },
	[CROSSMOD_SHURIKEN - CROSSMOD_TORNADO] = { .name = "Wood Shuriken", .how = "HOLD BRIEFLY", .word = "rabiring", .pose = "GROUND_THROW", .flies = "SHURIKEN_AIR1", .up = 18,
		.act = STRIKE_FLIES, .element = 4, .base = 0, .rate = 2, .charge = 20, .less = 5, .at = 7, .ends = 16, .each = 4 },
	[CROSSMOD_THORN - CROSSMOD_TORNADO] = { .name = "Thorn", .how = "HOLD: FULL ROW", .word = "create_thorn(", .pose = "SHOOT", .flies = "thorn:",
		.act = STRIKE_FLIES, .element = 4, .base = 5, .rate = 10, .charge = 100, .less = 5, .at = 6, .ends = 24, .each = 5 },
	[CROSSMOD_SPIKES - CROSSMOD_TORNADO] = { .name = "Ice spikes", .how = "HOLD: 2-3 AHEAD", .word = "make_icespike(", .pose = "CASTING", .flies = "ice:IceSpikeDown",
		.act = STRIKE_SPIKES, .element = 2, .base = 30, .rate = 20, .charge = 100, .less = 7, .at = 14, .ends = 48, .each = 12 },
#define STAR .boss = true, .rate = CROSSMOD_BOSS_RATE, .charge = 1
#define ARROW STAR, .word = "create_stararrow", .pose = "STARARROW", .flies = "stararrow:0", .up = 40, .act = STRIKE_FLIES, .at = 30, .ends = 59, .each = 8
#define FALL  STAR, .word = "create_kirakirameteor", .flies = "kirakirameteor:0", .act = STRIKE_FALLS, .at = 1, .ends = 4, .each = 30
#define MOON  STAR, .word = "create_moondance", .pose = "MOONDANCE", .flies = "moondance:0", .act = STRIKE_CIRCLES, .at = 61, .ends = 66, .each = 16
	[CROSSMOD_STAR_ARROW - CROSSMOD_TORNADO] = { .name = "Star Arrow", ARROW },
	[CROSSMOD_STAR_FALL - CROSSMOD_TORNADO] = { .name = "Falling Star", FALL },
	[CROSSMOD_MOON_DANCE - CROSSMOD_TORNADO] = { .name = "Moon Dance", MOON },
	[CROSSMOD_TWIN_ARROW - CROSSMOD_TORNADO] = { .name = "Twin Arrow", ARROW, .many = 2 },
	[CROSSMOD_STAR_SHOWER - CROSSMOD_TORNADO] = { .name = "Star Shower", FALL, .many = 3 },
	[CROSSMOD_STAR_LINE - CROSSMOD_TORNADO] = { .name = "Star Line", FALL, .many = 3, .line = true },
	[CROSSMOD_TWIN_MOON - CROSSMOD_TORNADO] = { .name = "Twin Moon", MOON, .many = 2 },
	[CROSSMOD_WARP - CROSSMOD_TORNADO] = { .name = "Warp", .boss = true, .word = "", .pose = "MOVE", .charge = 1, .act = STRIKE_WARPS, .at = 4, .ends = 8 },
#define OTHER(c) [c - CROSSMOD_TORNADO] = { .other = true, .word = "", .charge = 1
	OTHER(CROSSMOD_TORNADOS), .name = "Two tornados", .flies = "NADO", .act = STRIKE_FLIES, .element = STRIKE_WIND, .base = 5, .rate = 5, .each = 10, .push = true, .rows = 2 },
	OTHER(CROSSMOD_BURNERS), .name = "Burner", .flies = "TOP_BURNER_ATTACK", .act = STRIKE_BURNS, .element = 1, .base = 15, .rate = 10, .each = 30 },
	OTHER(CROSSMOD_TOWER), .name = "Fire tower", .pose = "THROW", .act = STRIKE_WALKS, .element = 1, .rate = 20, .at = 12, .ends = 74, .each = 12 },
	OTHER(CROSSMOD_CUBE), .name = "Ice cube", .pose = "CHOP", .act = STRIKE_FLIES, .element = 2, .at = 8, .ends = 26, .each = 9 },
	OTHER(CROSSMOD_BOMB), .name = "Big bomb", .pose = "THROW", .act = STRIKE_BLASTS, .base = 70, .rate = 10, .at = 24, .ends = 44, .where = STRIKE_AHEAD },
	OTHER(CROSSMOD_HOLY), .name = "Holy panel", .act = STRIKE_BLESSES, .at = 2, .ends = 14 },
	OTHER(CROSSMOD_GUST), .name = "Wind blast", .pose = "THROW", .flies = "NADO", .act = STRIKE_FLIES, .element = STRIKE_WIND, .rate = 5, .at = 6, .ends = 30, .each = 8, .push = true, .rows = 3, .wait = 600 },
	OTHER(CROSSMOD_GRENADES), .name = "Fire grenades", .pose = "THROW", .act = STRIKE_BLASTS, .element = 1, .rate = 10, .at = 12, .ends = 44, .each = 8, .many = 3, .where = STRIKE_AT_FOE, .wait = 480 },
	OTHER(CROSSMOD_BURST), .name = "Burst", .pose = "TORCH_BURST", .act = STRIKE_BLASTS, .element = 1, .rate = 5, .at = 10, .ends = 28, .where = 0, .wait = 180 },
	OTHER(CROSSMOD_VINES), .name = "Vines", .pose = "SWING_HAND", .flies = "vine:DEFAULT", .act = STRIKE_ROOTS, .element = 4, .base = 5, .rate = 5, .at = 20, .ends = 86, .each = 64, .many = 3, .wait = 1000 },
};
#define STRIKES (int)(sizeof strikes / sizeof *strikes)

const CrossmodStrike *crossmod_strike(CrossmodCharged c) {
	const int i = (int)c - CROSSMOD_TORNADO;
	return i >= 0 && i < STRIKES ? &strikes[i] : NULL;
}

static bool drawn(const Crossmod *m, const char *state) { return !state || crossmod_state(m, state); }

CrossmodCharged crossmod_strike_of(const Crossmod *m, const char *lua) {
	for (int i = 0; i < STRIKES; ++i) {
		const CrossmodStrike *s = &strikes[i];
		if (!s->boss && !s->other && strstr(lua, s->word) && drawn(m, s->pose) && drawn(m, s->held) && drawn(m, s->flies) && drawn(m, s->stays)) return (CrossmodCharged)(CROSSMOD_TORNADO + i);
	}
	return CROSSMOD_SHOT;
}

void crossmod_strike_boss(Crossmod *m, const char *lua) {
	m->nboss = 0;
	for (int i = 0; i < STRIKES && m->nboss < CROSSMOD_BOSS; ++i) {
		const CrossmodStrike *s = &strikes[i];
		const bool warps = s->act == STRIKE_WARPS;
		if (!s->boss || (warps && !m->nboss) || !strstr(lua, s->word) || !drawn(m, s->pose) || (s->flies && !crossmod_thing(m, s->flies))) continue;
		m->boss[m->nboss++] = (uint8_t)(CROSSMOD_TORNADO + i);
	}
	if (m->nboss && m->boss[m->nboss - 1] != CROSSMOD_WARP) m->nboss = 0;   /* (he could not move) */
	if (m->nboss) m->charged = (CrossmodCharged)m->boss[0];
}

int crossmod_strike_power(const CrossmodStrike *s, int attack) { return s->base + s->rate * attack; }
