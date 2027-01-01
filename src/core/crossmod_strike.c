/* crossmod_strike.h */
#include "crossmod_strike.h"

#include <string.h>

static const CrossmodStrike strikes[] = {
	[CROSSMOD_TORNADO - CROSSMOD_TORNADO] = { .name = "Tornado", .how = "HOLD: PUSHES BACK", .word = "create_tornado", .pose = "THROW", .flies = "NADO",
		.act = STRIKE_FLIES, .element = STRIKE_WIND, .base = 5, .rate = 5, .charge = 90, .less = 5, .at = 4, .ends = 26, .each = 10, .push = true },
	[CROSSMOD_SPARK - CROSSMOD_TORNADO] = { .name = "Spark Arm", .how = "HOLD: 3 ROWS", .word = "sparkarm", .pose = "SPARK_ARM_START", .held = "SPARK_ARM_LOOP", .stays = "SPARK_ARM_ATTACK_LOOP",
		.act = STRIKE_COLUMN, .element = 3, .base = 20, .rate = 20, .charge = 70, .less = 5, .at = 14, .hold = 16, .ends = 46, .each = 24 },
	[CROSSMOD_PLANET - CROSSMOD_TORNADO] = { .name = "Seek Planet", .how = "HOLD: FINDS A FOE", .word = "SeekPlanet", .pose = "ENERGY_BALL", .flies = "ENERGY_BALL",
		.act = STRIKE_SEEKS, .element = 4, .base = 20, .rate = 20, .charge = 85, .less = 5, .at = 18, .ends = 48, .each = 9 },
	[CROSSMOD_PRESS - CROSSMOD_TORNADO] = { .name = "Junk Press", .how = "HOLD: 3 AHEAD", .word = "CHARACTER_JUNK_PRESS", .pose = "JUNK_PRESS", .pictures = 6,
		.act = STRIKE_REACHES, .element = STRIKE_BREAK, .base = 40, .rate = 20, .charge = 95, .less = 5, .at = 5, .ends = 36, .each = 3 },
	[CROSSMOD_FIST - CROSSMOD_TORNADO] = { .name = "Metal Fist", .how = "HOLD: AT A FOE", .word = "METAL_FIST_COMPLETE", .pose = "METAL_FIST_COMPLETE",
		.act = STRIKE_STEPS, .element = STRIKE_BREAK, .base = 90, .rate = 20, .charge = 120, .less = 10, .at = 24, .ends = 48 },
	[CROSSMOD_FIRELINE - CROSSMOD_TORNADO] = { .name = "Fire Arm", .how = "HOLD: ALL THE ROW", .word = "CHARACTER_SPECIAL_LOOP", .pose = "SPECIAL", .held = "SPECIAL_LOOP",
		.act = STRIKE_FLAMES, .element = 1, .base = 15, .rate = 25, .charge = 90, .less = 5, .at = 12, .hold = 12, .ends = 72 },
	[CROSSMOD_BURNER - CROSSMOD_TORNADO] = { .name = "Strike Burner", .how = "HOLD: 3 AHEAD", .word = "BURNER_ARM_LOOP", .pose = "BURNER_ARM_START", .held = "BURNER_ARM_LOOP", .stays = "ARM_FLAME",
		.act = STRIKE_JET, .element = 1, .base = 30, .rate = 20, .charge = 95, .less = 5, .at = 12, .hold = 12, .ends = 62, .each = 45 },
	[CROSSMOD_FIREBALL - CROSSMOD_TORNADO] = { .name = "Hadouken", .how = "HOLD", .word = "HADOUKEN", .pose = "HADOUKEN", .flies = "FIREBALL", .up = 32,
		.act = STRIKE_FLIES, .element = 1, .base = 20, .rate = 20, .charge = 75, .less = 5, .at = 12, .ends = 36, .each = 6 },
	[CROSSMOD_MAGICIAN - CROSSMOD_TORNADO] = { .name = "Magician Girl", .how = "HOLD: HER SPELL", .word = "DMG_SPELL", .pose = "CARD_SUMMON", .flies = "DMG_SPELL", .stays = "DMG_CHARGE", .up = 18,
		.act = STRIKE_FLIES, .base = 30, .rate = 15, .charge = 70, .less = 5, .at = 34, .ends = 56, .each = 6 },
	[CROSSMOD_BIKE - CROSSMOD_TORNADO] = { .name = "Casket Bike", .how = "HOLD: RIDES THE ROW", .word = "BIKE_LOOP", .pose = "BIKE_LOOP", .held = "BIKE_LOOP",
		.act = STRIKE_RIDES, .element = STRIKE_BREAK, .base = 100, .rate = 10, .charge = 120, .less = 10, .at = 10, .hold = 1, .ends = 12 },
	[CROSSMOD_SHURIKEN - CROSSMOD_TORNADO] = { .name = "Wood Shuriken", .how = "HOLD BRIEFLY", .word = "rabiring", .pose = "GROUND_THROW", .flies = "SHURIKEN_AIR1", .up = 18,
		.act = STRIKE_FLIES, .element = 4, .base = 0, .rate = 2, .charge = 20, .less = 5, .at = 7, .ends = 16, .each = 4 },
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
		if (strstr(lua, s->word) && drawn(m, s->pose) && drawn(m, s->held) && drawn(m, s->flies) && drawn(m, s->stays)) return (CrossmodCharged)(CROSSMOD_TORNADO + i);
	}
	return CROSSMOD_SHOT;
}

int crossmod_strike_power(const CrossmodStrike *s, int attack) { return s->base + s->rate * attack; }
