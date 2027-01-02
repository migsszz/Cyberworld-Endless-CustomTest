/* own_foe.h */
#include "own_foe.h"

#include "custom_hero.h"
#include "lib_mode.h"
#include "run.h"

int own_foe_debug;
int own_foe_tier(int tier) { return own_foe_debug >= OWN_FOE_TIERS ? own_foe_debug / OWN_FOE_TIERS : tier; }
static bool none;

static uint32_t dice(int depth, uint32_t salt) {
	uint32_t h = (run.seed ^ salt ^ (uint32_t)depth * 0x9E3779B9u) * 2654435761u;
	return (h ^ h >> 15) * 0x85EBCA6Bu >> 9;
}

void own_foe_none(bool shared) { none = shared; }

uint32_t own_foe_draw(int depth, uint32_t salt) {
	uint32_t there[CUSTOM_FOES], n = 0;
	const int all = custom_hero_foes(there);
	const int asked = own_foe_debug % OWN_FOE_TIERS;
	if (asked > 0) return asked <= all ? there[asked - 1] : 0;
	if (none) return 0;
	for (int k = 0; k < all; ++k)
		if (there[k] != run.character && !(run_liberation() && lib_custom_navi(there[k]))) there[n++] = there[k];
	return n ? there[dice(depth, salt) % n] : 0;
}

uint32_t own_foe_once_in(int depth, uint32_t salt, int each) {
	if (own_foe_debug <= 0 && dice(depth, salt ^ 0x6F6E6365u) % (uint32_t)each) return 0;
	return own_foe_draw(depth, salt);
}
