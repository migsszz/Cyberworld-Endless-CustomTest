/* Options' Add-ons page (options_state.h), opened from the title's Game
 * page under ROMs: in a build that knows a hack of BN6 (rom_hack.h) the hack
 * on or off, and each of its parts (rom_hack_parts.h); then the custom
 * Crosses' lines (options_cross.c). The ROM is put
 * together as the game starts, so what is turned here plays from the next
 * start on; the box says so where it is not what plays now. */
#include "options_state.h"

#include <stdio.h>

#include "audio.h"
#include "game.h"
#include "options_text.h"
#include "platform.h"
#include "rom.h"
#include "rom_hack_parts.h"
#include "settings_line.h"

static HackFound found;   /* (as the page opened) */
static bool choosing;      /* (Patches' chooser is open) */
static int said;           /* (what it came to, an OptionsWord, till the page is looked through again; 0 none) */

static bool hacks(void) { return rom_hack_at(0) != NULL; }

bool options_addons_here(void) { return hacks() || options_cross_here(); }

void options_addons_look(void) {
	found = rom_hack_look(launcher_rom_dir());
	said = 0;
	if (options_cross_here()) options_cross_look();
}

/* The i-th hack where it is there, else NULL */
static const RomHack *there(int i) { return found.hacks & 1u << i ? rom_hack_at(i) : NULL; }

static bool several(void) { return (found.hacks & (found.hacks - 1)) != 0; }

/* The hack chosen, NULL for the cartridge: without that the one that is in where none is */
static const RomHack *chosen(void) {
	for (int i = 0; rom_hack_at(i); ++i)
		if (there(i) && rom_preferred(rom_hack_at(i))) return there(i);
	return found.cartridge ? NULL : R.layout->hack;
}

/* Both versions there, and chosen to play as one from the first of them */
static bool pair(void) { return there(0) && there(1); }
static bool unified(void) { return pair() && rom_hack_unified_wanted() && chosen() == there(0); }

const char *options_addons_title(void) {
	const RomHack *plays = chosen();
	if (!hacks()) return options_word(OW_CROSS_TITLE);
	if (unified()) return options_word(OW_ADDON_UNIFIED);
	if (plays) return plays->title;
	for (int i = 0; !several() && rom_hack_at(i); ++i)
		if (there(i)) return rom_hack_at(i)->title;
	return options_word(OW_ADDON_NONE);
}

/* How many hacks there are, `in` how many of them are found */
static int counted(int *in) {
	int all = 0;
	for (*in = 0; rom_hack_at(all); ++all) *in += there(all) != NULL;
	return all;
}

const char *options_addons_value(int kind) {
	if (kind == LINE_PATCHES) {
		static char s[24];
		int in, all = counted(&in);
		snprintf(s, sizeof s, "%d/%d %s", in, all, options_word(OW_PATCHES_FOUND));
		return s;
	}
	const RomHack *plays = kind == LINE_ADDON && several() ? chosen() : NULL;
	return !plays ? NULL : unified() ? options_word(OW_ADDON_UNIFIED) : plays->title;
}

/* The next of the hacks there on from the one chosen (or back), the cartridge between the last and the first */
static const RomHack *next_of(int dir) {
	int all = 0, at = -1;
	while (rom_hack_at(all)) ++all;
	for (int i = 0; i < all; ++i)
		if (rom_hack_at(i) == chosen()) at = i;
	do at = dir < 0 ? (at < 0 ? all - 1 : at - 1) : (at + 1 < all ? at + 1 : -1);
	while (at < 0 ? !found.cartridge : !there(at));
	return at < 0 ? NULL : rom_hack_at(at);
}

int options_addons_lines(int *kinds) {
	int n = 0;
	for (int k = LINE_ADDON; hacks() && k <= LINE_ADDON_LAST; ++k) {
		kinds[n++] = k;
		if (k == LINE_ADDON) kinds[n++] = LINE_PATCHES;
	}
	return n + (options_cross_here() ? options_cross_lines(kinds + n) : 0);
}

/* The line's next choice: none, each there, then both as one */
static bool choose_next(int dir) {
	const bool both = unified();
	const RomHack *next = both && dir < 0 ? there(1) : both ? NULL : next_of(dir);
	/* (past the last, or back from none) */
	bool to_both = !both && pair() && (dir < 0 ? !chosen() || (!found.cartridge && chosen() == there(0)) : chosen() == there(1));
	if (both && dir >= 0 && !found.cartridge) next = there(0);
	return rom_choice_write(to_both ? there(0) : next, to_both);
}

static HackPart part_of(int kind) { return (HackPart)(kind - LINE_ADDON - 1); }

/* Both files there: without the hack nothing turns on, without its cartridge it plays, and whole */
static bool turns(void) { return found.hacks && found.cartridge; }

bool options_addons_on(int kind) {
	if (kind == LINE_ADDON) return chosen() != NULL;
	return !found.cartridge || rom_hack_wanted() & 1u << part_of(kind);
}

bool options_addons_rests(int kind) { return kind == LINE_PATCHES ? false : kind == LINE_ADDON ? !turns() && !several() : !turns() || !chosen(); }

/* Whether the line as it stands is not what plays now */
static bool waits(int kind) {
	if (kind == LINE_PATCHES) return false;
	if (chosen() != R.layout->hack || (chosen() && pair() && unified() != rom_hack_unified())) return true;
	if (kind == LINE_ADDON || !turns() || !chosen()) return false;
	return options_addons_on(kind) != !!(R.layout->hack_parts & 1u << part_of(kind));
}

static void part_keep(HackPart part, bool on) {
	char path[600];
	rom_hack_want(part, on);
	snprintf(path, sizeof path, "%s/settings.ini", data_home());
	settings_line_write(path, rom_hack_part_key(part), on ? "on" : "off", options_addon_note());
	platform_persist();
}

bool options_addons_turn(int kind, int dir) {
	if (kind == LINE_ADDON) return (turns() || several()) && choose_next(dir);
	if (!turns()) return false;
	part_keep(part_of(kind), !options_addons_on(kind));
	return true;
}

/* ---- Patches ---- */

bool options_addons_choose(void) {
	said = 0;
	return choosing = launcher_patches_open();
}

bool options_addons_choosing(void) {
	if (!choosing) return false;
	int end = launcher_patches_done();
	if (!end) return true;
	choosing = false;
	if (end == PATCHES_CANCELLED) return true;
	unsigned was = found.hacks;
	options_addons_look();
	if (found.hacks == was) said = end == PATCHES_LOST ? OW_PATCHES_LOST : OW_PATCHES_SAME;
	audio_sfx(said ? SFX_ERROR : SFX_CONFIRM);
	return true;   /* (the dialog's confirming key on this frame is not the page's) */
}

/* What was found, and how the rest is added */
static const char *patches_note(void) {
	static char s[160];
	if (choosing) return options_word(OW_PATCHES_OPEN);
	if (said) return options_word((OptionsWord)said);
	int in, all = counted(&in);
	size_t n = 0;
	for (int i = 0; i < all; ++i)
		n += (size_t)snprintf(s + n, sizeof s - n, "%s%s: %s.", i ? " " : "", rom_hack_at(i)->title, options_word(there(i) ? OW_PATCHES_FOUND : OW_PATCHES_MISSING));
	if (in < all || launcher_patches_can())
		snprintf(s + n, sizeof s - n, " %s", options_word(launcher_patches_can() ? OW_PATCHES_PICK : OW_PATCHES_PUT));
	return s;
}

bool options_addons_resets(void) { return turns() && rom_hack_wanted() != HACK_ALL; }

void options_addons_defaults(void) {
	for (int p = 0; p < HACK_PARTS; ++p)
		if (!(rom_hack_wanted() & 1u << p)) part_keep((HackPart)p, true);
}

const char *options_addons_label(int kind) { return waits(kind) ? options_word(OW_NEXT_START) : NULL; }

const char *options_addons_note(int kind) {
	if (kind == LINE_PATCHES) return patches_note();
	if (!found.hacks) return options_word(launcher_here() ? OW_ADDON_MISSING_NOTE : OW_ADDON_PUT_NOTE);
	if (!found.cartridge) return options_word(OW_ADDON_WHOLE_NOTE);
	if (kind == LINE_ADDON && several()) return options_word(unified() ? OW_ADDON_UNIFIED_NOTE : pair() && chosen() ? OW_ADDON_ALONE_NOTE : OW_ADDON_WHICH_NOTE);
	/* (with the code of the same ROM every one of its characters fits) */
	bool on = options_addons_on(kind);
	if (kind == LINE_ADDON_SPRITES && on == options_addons_on(LINE_ADDON_ENEMIES) && on == options_addons_on(LINE_ADDON_CHIPS) && on == options_addons_on(LINE_ADDON_LAST))
		return options_word(on ? OW_SPRITES_ALL_NOTE : OW_SPRITES_NONE_NOTE);
	return options_word((OptionsWord)(OW_ADDON_ON_NOTE + 2 * (kind - LINE_ADDON) + !on));
}

const char *options_addons_word(int kind) {
	if (kind == LINE_PATCHES) return "patches";
	static const char *const words[] = { "addon", "sprites", "sounds", "music", "ui", "enemies", "chips", "crosses" };
	return words[kind - LINE_ADDON];
}
