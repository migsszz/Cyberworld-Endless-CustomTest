/* A guardian's title card and BN4's bracket screen (boss_rounds.h). */
#include "boss_rounds.h"

#include <stdio.h>
#include <stdlib.h>

#include "bn6_fields.h"
#include "bn6_shop.h"
#include "bracket.h"
#include "cinema.h"
#include "custom_hero.h"
#include "custom_mate.h"
#include "debug.h"
#include "director_folder.h"
#include "emu.h"
#include "encounter.h"
#include "gfx.h"
#include "guardians.h"
#include "net.h"
#include "platform.h"
#include "rival_fight.h"
#include "story_words.h"
#include "xbracket_faces.h"

static uint32_t opened;      /* the frame the bracket opened at */
static uint32_t enter[4];    /* where the map entered again put MegaMan, before it was made his place */
static const uint32_t ENTER[4] = { BN6_ENTER_X, BN6_ENTER_Y, BN6_ENTER_Z, BN6_ENTER_FACING };

void boss_title(int navi, int version, int round) {
	const Guardian *gd = guardian(navi);
	static const char *const suffix[3] = { "", " EX", " SP" }, *const older[4] = { "", " V2", " V3", " SP" };
	char name[40], top[48];
	/* (BN5's by its own versions' names) */
	if (guardian_moved(navi)) snprintf(name, sizeof name, "%s%s", gd->name, older[version < 0 || version > 3 ? 0 : version]);
	else snprintf(name, sizeof name, "%s%s", gd->name, suffix[version < 0 || version > 2 ? 0 : version]);
	snprintf(top, sizeof top, "Guardian of %s", guardian_area_in_text(layer.biome, run.side_kind));
	/* (a tournament's round over his name: docs/game/tournament.md, The card) */
	if (round >= 0) snprintf(top, sizeof top, "%s", bracket_round_label(round));
	/* The first meeting keeps the whole pose. On a rematch the seal
	 * still closes, but the introduction is shorter. */
	int frames = round >= 0 ? 170 : guardian_known(navi) ? 88 : 154;
	cinema_title(top, name, gd->epithet, rgba(gd->r, gd->g, gd->b, 255), frames, round < 0);
}

void boss_title_own(uint32_t id, int tier, int round) {
	char top[48], name[48];
	snprintf(name, sizeof name, "%s%s", custom_mate_name(id), rival_tier_mark(tier));
	if (round >= 0) snprintf(top, sizeof top, "%s", bracket_round_label(round));
	else snprintf(top, sizeof top, "Guardian of %s", guardian_area_in_text(layer.biome, run.side_kind));
	cinema_title(top, name, "Challenger", rgba(255, 222, 112, 255), 170, round < 0);
}

/* his portrait on his plate, till the next bracket is shown */
static void own_plate(const RunBracket *b) {
	static int dressed;
	static char path[1400];
	CrossmodSprite mug = { 0 };
	if (dressed) xbracket_face_own(dressed, NULL, 0);
	dressed = 0;
	if (!b->own) return;
	const int navi = bracket_own_plate(b);
	if (custom_hero_path(b->own_id, path, sizeof path) && custom_hero_mug(path, &mug) && xbracket_face_own(navi, mug.data, mug.size)) dressed = navi;
	if (emu_debug_on()) fprintf(stderr, "bracket: %s %s\n", custom_mate_name(b->own_id), dressed ? "on a plate of his own" : "has no portrait for a plate");
	free(mug.data);
}

void boss_title_unknown(void) {
	char top[24];
	snprintf(top, sizeof top, "Layer %d", run.depth);
	cinema_title(top, "UNKNOWN", "Who's in there?", rgba(255, 222, 112, 255), 154, true);
}

void boss_bracket_open(const RunBracket *b, int won, bool out) {
	XbrEntrant e[BN4_ENTRANTS];
	bracket_entrants(b, won, out, e);
	own_plate(b);
	cinema_letterbox(false);
	emu_encounters_hold(true);
	opened = P.frame;
	/* (the map entered again after it brings MegaMan back where he stands,
	 * not to the layer's arrival: measured, he came back at its start) */
	const uint32_t here[4] = { emu_read32(BN6_PLAYER_X), emu_read32(BN6_PLAYER_Y), emu_read32(BN6_PLAYER_Z), emu_read8(BN6_PLAYER_FACING) };
	for (int i = 0; i < 4; ++i) {
		enter[i] = emu_read32(ENTER[i]);
		emu_write32(ENTER[i], here[i]);
	}
	bool shown = xbracket_open(bracket_tournament(b->rank), e);
	if (emu_debug_on()) fprintf(stderr, "bracket: %d rounds won, %s at frame %u\n", won, shown ? "shown" : "not shown", (unsigned)P.frame);
}

bool boss_bracket_back(int t) {
	uint32_t away = P.frame - opened - (uint32_t)t;
	if (!((away > 30 && t > 20) || t > 240)) return false;
	for (int i = 0; i < 4; ++i) emu_write32(ENTER[i], enter[i]);
	return true;
}
