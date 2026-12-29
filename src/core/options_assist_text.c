/* options_assist_text.h. */
#include "options_assist_text.h"

#define MOST 5   /* the choices a line has at most */

static const struct { const char *name, *value[MOST], *note[MOST]; } words[ASSIST_COUNT] = {
	[ASSIST_TAKEN] = { "Damage taken", { "100%", "75%", "50%", "25%", "None" },
		{ "MegaMan loses as much HP to a hit as in BN6", "MegaMan loses three quarters of the HP to a hit",
		"MegaMan loses half the HP to a hit", "MegaMan loses a quarter of the HP to a hit", "MegaMan loses no HP. Hits still knock him back" } },
	[ASSIST_DEALT] = { "Damage dealt", { "100%", "150%", "200%", "300%" },
		{ "Enemies lose as much HP to a hit as in BN6", "Enemies lose half as much HP again to a hit", "Enemies lose twice the HP to a hit",
		"Enemies lose three times the HP to a hit" } },
	[ASSIST_HP] = { "HP after battle", { "As it is", "Full" },
		{ "MegaMan goes on with the HP he has left", "MegaMan has full HP again after every battle" } },
	[ASSIST_DEFEAT] = { "After a defeat", { "Run ends", "Last save" },
		{ "The run is over when MegaMan is deleted", "You go on from your last save, with full HP" } },
	[ASSIST_PRICES] = { "Healing prices", { "Rising", "Flat" },
		{ "SubChips that heal cost more in every act", "SubChips that heal cost what they do in the first act" } },
	[ASSIST_RANDOM] = { "Random battles", { "All", "Half", "None" },
		{ "Viruses find MegaMan as often as in BN6", "Viruses find MegaMan half as often",
		"Viruses never find MegaMan. Guardians and challenges still wait" } },
	[ASSIST_SPEED] = { "Battle speed", { "100%", "90%", "80%", "70%", "60%" },
		{ "Battles run at BN6's pace", "Battles run a little slower", "Battles run slower, with more time to react",
		"Battles run slower, with more time to react", "Battles run much slower, with more time to react" } },
	[ASSIST_COLOURS] = { "Colour filter", { "Off", "Protan", "Deutan", "Tritan" },
		{ "Can you tell all of these apart?", "For eyes weak in red. Green turns bluer", "For eyes weak in green. Green turns bluer",
		"For eyes weak in blue. Yellow turns redder" } },
	[ASSIST_STRENGTH] = { "Filter strength", { "100%", "75%", "50%", "25%" },
		{ "The whole filter. Try less if it looks too strong", "Three quarters of the filter", "Half the filter", "A quarter of the filter" } },
	[ASSIST_FLASHES] = { "Flashes", { "Full", "Soft" },
		{ "Flashes are as bright as in BN6", "Sudden bright pictures come in dim. They can still flicker" } },
	[ASSIST_SHAKING] = { "Shaking", { "Full", "Off" },
		{ "The screen shakes at quakes and big hits", "The screen holds still" } },
};

const char *assist_name(Assist a) { return words[a].name; }
const char *assist_value(Assist a, int choice) { return words[a].value[choice]; }
const char *assist_note(Assist a, int choice) { return words[a].note[choice]; }
const char *assist_rest_note(void) { return "Everyone plays the same here. Your own runs keep this setting"; }
const char *assist_single_label(void) { return "SINGLE PLAYER"; }

const char *assist_setting_note(Assist a) {
	static const char *const notes[ASSIST_COUNT] = {
		[ASSIST_TAKEN] = "\n# damage_taken: the share of a hit's HP MegaMan loses, in percent: 100 is\n"
			"# BN6's, or 75, 50, 25 or 0. Options' Accessibility changes it too. This\n"
			"# line and those after it down to battle_speed change your own runs\n"
			"# alone, never the week's net or the Net Square.\n",
		[ASSIST_DEALT] = "\n# damage_dealt: the same for enemies: 100, 150, 200 or 300.\n",
		[ASSIST_HP] = "\n# hp_after_battle: kept leaves MegaMan the HP he has, full fills it.\n",
		[ASSIST_DEFEAT] = "\n# after_defeat: run_ends as designed, or last_save: a deletion leads back\n"
			"# to the run's last save, with full HP.\n",
		[ASSIST_PRICES] = "\n# healing_prices: rising with the acts as designed, or flat at the first\n"
			"# act's.\n",
		[ASSIST_RANDOM] = "\n# random_battles: all as in BN6, half of them, or none.\n",
		[ASSIST_SPEED] = "\n# battle_speed: a fight's pace in percent: 100, 90, 80, 70 or 60.\n",
		[ASSIST_COLOURS] = "\n# colour_filter: off, or colours moved apart for an eye weak in red\n"
			"# (protan), in green (deutan) or in blue (tritan).\n",
		[ASSIST_STRENGTH] = "\n# colour_filter_strength: how much of it, in percent: 100, 75, 50 or 25.\n",
		[ASSIST_FLASHES] = "\n# flashes: full as in BN6, or soft: a picture suddenly much brighter\n"
			"# than the one before comes in dim. It lowers a flash, it does not promise\n"
			"# a picture without any.\n",
		[ASSIST_SHAKING] = "\n# shaking: full as in BN6, or off: the picture holds still.\n",
	};
	return notes[a];
}
