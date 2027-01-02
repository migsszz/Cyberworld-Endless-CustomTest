/* rival_fight.h */
#include "rival_fight.h"

#include "battle_hurt.h"
#include "guardians.h"
#include "loot.h"
#include "own_foe.h"
#include "rival_field.h"
#include "run.h"

#define STAND_IN 1   /* (any of BN6's own Navis, whose place on the field is his) */

int rival_tier(int navi, int version) {
	if (guardian_moved(navi)) return version <= 0 ? 0 : version < 3 ? 1 : 2;
	return version < 0 ? 0 : version > 2 ? 2 : version;
}

const char *rival_tier_mark(int tier) { return tier == 1 ? " EX" : tier == 2 ? " SP" : ""; }

bool rival_fight_next(uint32_t id, int hp, int tier, Encounter *e) {
	tier = own_foe_tier(tier);
	if (!rival_field_next(id, hp, tier)) return false;
	battle_hurt_settle();
	*e = make_boss_at(run.depth, run.biome, STAND_IN, 0);
	return true;
}

void rival_fight_over(void) {
	rival_field_over();
	battle_hurt_settle();
}
