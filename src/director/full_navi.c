/* full_navi.h */
#include "full_navi.h"

#include "battle_hurt.h"
#include "bn6.h"
#include "bn6_link.h"
#include "bn6_navicust.h"
#include "custom_hero.h"
#include "director_dark.h"
#include "emu.h"
#include "gamecall.h"
#include "navi_played.h"
#include "navi_powers5.h"
#include "navi_traits.h"
#include "net.h"
#include "run.h"

#define HEALED 10   /* percent of his max HP a DarkChip used gives back */

/* the bugs of the battle after `fought` of them on this layer */
static void roll(unsigned fought) { navi_traits_bugs((run.layer_seed ^ (fought + 1) * 2654435761u) * 1103515245u + 12345u); }

void full_navi_wear(void) {
	static char path[1400];
	CrossmodTraits t;
	navi_traits_set(run_full() && custom_hero_path(run.character, path, sizeof path) && crossmod_traits(path, &t) && crossmod_traits_any(&t) ? &t : NULL);
	battle_hurt_settle();
	roll(0);
}

static void stat16(uint32_t at, int v) {
	uint16_t w = (uint16_t)v;
	emu_write(at, &w, sizeof w);
}

void full_navi_begin(void) {
	const CrossmodTraits *t = navi_traits();
	if (!t) return;
	int base = emu_read16(BN6_NAVI_BASE_MAX_HP) * t->hp / 100;
	stat16(BN6_NAVI_BASE_MAX_HP, base > 10 ? base : 10);
	roll(0);
	game_call(BN6_NAVICUST_RELOAD, 0, 0);
	stat16(BN6_NAVI_HP, emu_read16(BN6_NAVI_MAX_HP));
	dark_bring(t->dark, run.seed);
}

void full_navi_fought(unsigned battles) {
	const CrossmodTraits *t = navi_traits();
	if (!t || !(t->has & TRAIT_BUGS)) return;
	const int hp = emu_read16(BN6_NAVI_HP);
	roll(battles);
	game_call(BN6_NAVICUST_RELOAD, 0, 0);
	stat16(BN6_NAVI_HP, hp);
}

bool full_navi_dark(void) {
	const CrossmodTraits *t = navi_traits();
	if (!t || !(t->has & TRAIT_DARK_HEALS)) return false;
	int max = emu_read16(BN6_NAVI_MAX_HP), hp = emu_read16(BN6_NAVI_HP) + max * HEALED / 100;
	stat16(BN6_NAVI_HP, hp < max ? hp : max);
	return true;
}

/* who MegaMan's place in battle is BN6's own of (navi_played.h), by his number, 0 himself */
static int fights_as(void) {
	const uint32_t he = emu_read32(BN6_BATTLE_PLAYERS);
	const int id = he ? emu_read16(he + BN6_T1_NAME_ID) - 0x1A0 : 0;
	return id > 0 && id <= NAVI_PLAYED_LAST ? id : 0;
}

void full_navi_describe(FILE *f) {
	fprintf(f, "fightsas %d\nfightsfive %d\n", fights_as(), navi_powers5_now());
	char say[320];
	const CrossmodTraits *t = navi_traits();
	fprintf(f, "traits %s\n", t ? crossmod_traits_say(say, sizeof say, t) : "none");
	const CrossmodTraits *ally = navi_traits_ally();
	if (!ally) fprintf(f, "allytraits none\n");
	else fprintf(f, "allytraits %s\nallystats custom %d armor %d\n", crossmod_traits_say(say, sizeof say, ally), emu_read8(BN6_NAVI_STATS + BN6_NS_CUSTOM), emu_read8(BN6_NAVI_STATS + BN6_NS_SUPER_ARMOR));
	if (!t) return;
	fprintf(f, "navistats custom %d mega %d giga %d armor %d float %d shirt %d barrier %d left %d base %d\n", emu_read8(BN6_NAVI_STATS + BN6_NS_CUSTOM),
		emu_read8(BN6_NAVI_MEGA_LEVEL), emu_read8(BN6_NAVI_GIGA_LEVEL), emu_read8(BN6_NAVI_STATS + BN6_NS_SUPER_ARMOR), emu_read8(BN6_NAVI_STATS + BN6_NS_FLOAT_SHOE),
		emu_read8(BN6_NAVI_STATS + BN6_NS_UNDER_SHIRT), emu_read8(BN6_NAVI_STATS + BN6_NS_BARRIER), emu_read8(BN6_NAVI_STATS + BN6_NS_LEFT), emu_read16(BN6_NAVI_BASE_MAX_HP));
	fprintf(f, "navibugs hp %d custom %d buster %d open %d barrier %d attack %d\n", emu_read8(BN6_BATTLE_NAVI + BN6_NS_HP_BUG), emu_read8(BN6_BATTLE_NAVI + BN6_NS_CUST_HP_BUG),
		emu_read8(BN6_BATTLE_NAVI + BN6_NS_BUSTER_BUG), emu_read8(BN6_BATTLE_NAVI + BN6_NAVI_NUMBROPN), emu_read8(BN6_BATTLE_NAVI + BN6_NS_BARRIER), emu_read8(BN6_BATTLE_NAVI + BN6_NS_ATTACK));
}
