/* run_hero.h. */
#include "run_hero.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "cross_choice.h"
#include "custom_cross.h"
#include "custom_hero.h"
#include "lib_body.h"
#include "liberation_battle.h"
#include "liberation_board.h"
#include "liberation_team.h"
#include "run.h"
#include "soulunite.h"

#define NAVIS (MATE_TOADMAN - MATE_PROTOMAN + 1 + MATE_CHARGEMAN - MATE_HEATMAN + 1)

static bool there(int navi) { return custom_cross_here() && (lib_mate_cross(navi) || lib_body_there(navi)); }

/* the games' Navis here, BN6's first */
static int navis(int navi[NAVIS]) {
	int n = 0;
	for (int m = MATE_HEATMAN; m <= MATE_CHARGEMAN; ++m) if (there(m)) navi[n++] = m;
	for (int m = MATE_PROTOMAN; m <= MATE_TOADMAN; ++m) if (there(m)) navi[n++] = m;
	return n;
}

int run_hero_base(void) {
	int navi[NAVIS];
	return 1 + navis(navi);
}

int run_hero_count(void) { return run_hero_base() + custom_hero_count(); }

int run_hero_mate(int k) {
	int navi[NAVIS];
	return k > 0 && k <= navis(navi) ? navi[k - 1] : 0;
}

int run_hero_custom(int k) { return k >= run_hero_base() ? k - run_hero_base() : -1; }

uint32_t run_hero_id(int k) {
	const int own = run_hero_custom(k);
	return own >= 0 ? custom_hero_id(own) : (uint32_t)run_hero_mate(k);
}

const char *run_hero_name(int k) {
	const int own = run_hero_custom(k), navi = run_hero_mate(k);
	return own >= 0 ? custom_hero_name(own) : navi ? lib_navi_name(navi) : "MegaMan";
}

int run_hero_at(uint32_t id) {
	const int base = run_hero_base();
	if (id >= CUSTOM_HERO_IDS) {
		const int own = custom_hero_at(id);
		return own < 0 || own >= custom_hero_count() ? -1 : base + own;
	}
	for (int k = 0; k < base; ++k)
		if ((uint32_t)run_hero_mate(k) == id) return k;
	return -1;
}

/* (kept in the same line as a mod's file, whose name never begins so) */
#define LAST_NAVI "#navi "

int run_hero_last(void) {
	const char *last = cross_choice()->last;
	const size_t n = sizeof LAST_NAVI - 1;
	const int at = !strncmp(last, LAST_NAVI, n) ? run_hero_at((uint32_t)atoi(last + n)) : custom_hero_last() < 0 ? 0 : run_hero_base() + custom_hero_last();
	return at < 0 ? 0 : at;
}

void run_hero_dived(int k) {
	char s[24];
	const int navi = run_hero_mate(k);
	if (!navi) { custom_hero_dived(run_hero_custom(k)); return; }
	snprintf(s, sizeof s, LAST_NAVI "%d", navi);
	cross_choice_dived(s);
}

int run_hero_navi(void) { return run.character < CUSTOM_HERO_IDS ? (int)run.character : 0; }

void run_hero_wear(void) {
	const int navi = run_hero_navi();
	if (navi && there(navi) && lib_body_dive(navi)) {
		const int form = lib_body_form(navi);
		const bool himself = lib_body_played(navi) || lib_body_five(navi);
		lib_body_fights(navi);
		lib_battle_run(!form && !himself && soulunite_mate(navi) ? navi : 0, form);
		return;
	}
	lib_body_fights(0);
	lib_battle_run(0, 0);
	if (navi) fprintf(stderr, "character: his game's ROM is gone: MegaMan dives\n");
	custom_hero_wear(navi ? 0 : run.character);
}
