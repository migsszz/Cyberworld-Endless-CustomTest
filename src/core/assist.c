/* assist.h. The Accessibility page's choices, held by the line. */
#include "assist.h"

#include <string.h>

#define MOST 5   /* the choices a line has at most */

/* (a percent's word is its number, so that 0 reads as none lost) */
static const struct { const char *key, *word[MOST]; short percent[MOST]; } lines[ASSIST_COUNT] = {
	[ASSIST_TAKEN] = { "damage_taken", { "100", "75", "50", "25", "0" }, { 100, 75, 50, 25, 0 } },
	[ASSIST_DEALT] = { "damage_dealt", { "100", "150", "200", "300" }, { 100, 150, 200, 300 } },
	[ASSIST_HP] = { "hp_after_battle", { "kept", "full" }, { 0 } },
	[ASSIST_DEFEAT] = { "after_defeat", { "run_ends", "last_save" }, { 0 } },
	[ASSIST_PRICES] = { "healing_prices", { "rising", "flat" }, { 0 } },
	[ASSIST_RANDOM] = { "random_battles", { "all", "half", "none" }, { 0 } },
	[ASSIST_SPEED] = { "battle_speed", { "100", "90", "80", "70", "60" }, { 100, 90, 80, 70, 60 } },
	[ASSIST_COLOURS] = { "colour_filter", { "off", "protan", "deutan", "tritan" }, { 0 } },
	[ASSIST_STRENGTH] = { "colour_filter_strength", { "100", "75", "50", "25" }, { 100, 75, 50, 25 } },
	[ASSIST_FLASHES] = { "flashes", { "full", "soft" }, { 0 } },
	[ASSIST_SHAKING] = { "shaking", { "full", "off" }, { 0 } },
};

/* (set between frames, read by the hooks on the core's thread too) */
static volatile signed char choice[ASSIST_COUNT];
static volatile unsigned rests;   /* a bit each of AssistRest */

int assist_choices(Assist a) {
	int n = 0;
	while (n < MOST && lines[a].word[n]) ++n;
	return n;
}

int assist_choice(Assist a) { return choice[a]; }

void assist_set(Assist a, int c) { choice[a] = (signed char)(c >= 0 && c < assist_choices(a) ? c : 0); }

int assist_now(Assist a) { return assist_plays(a) && rests ? 0 : choice[a]; }

int assist_percent(Assist a) { return lines[a].percent[assist_now(a)]; }

bool assist_helps(void) {
	for (int a = 0; a < ASSIST_COUNT; ++a)
		if (assist_plays((Assist)a) && assist_now((Assist)a)) return true;
	return false;
}

void assist_rest(AssistRest where, bool on) { rests = on ? rests | 1u << where : rests & ~(1u << where); }

bool assist_rests(void) { return rests != 0; }

const char *assist_key(Assist a) { return lines[a].key; }

const char *assist_word(Assist a, int c) { return c >= 0 && c < assist_choices(a) ? lines[a].word[c] : lines[a].word[0]; }

bool assist_read_line(const char *key, const char *word) {
	for (int a = 0; a < ASSIST_COUNT; ++a) {
		if (strcmp(key, lines[a].key)) continue;
		int c = assist_choices((Assist)a) - 1;
		while (c > 0 && strcmp(word, lines[a].word[c])) --c;
		assist_set((Assist)a, c);
		return true;
	}
	return false;
}
