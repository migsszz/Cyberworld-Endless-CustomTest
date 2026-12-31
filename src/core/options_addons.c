/* Options' Add-ons page (options_state.h), opened from the title's Game
 * page under ROMs in a build that knows a hack of BN6 (rom_hack.h): the hack
 * on or off, and each of its parts (rom_hack_parts.h). The ROM is put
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

bool options_addons_here(void) { return rom_hack_at(0) != NULL; }

void options_addons_look(void) { found = rom_hack_look(); }

const char *options_addons_title(void) { return found.hack ? found.hack->title : rom_hack_at(0)->title; }

int options_addons_lines(int *kinds) {
	int n = 0;
	for (int k = LINE_ADDON; k <= LINE_ADDON_LAST; ++k) kinds[n++] = k;
	return n;
}

static HackPart part_of(int kind) { return (HackPart)(kind - LINE_ADDON - 1); }

/* Both files there: without the hack nothing turns on, without its cartridge it plays, and whole */
static bool turns(void) { return found.hack && found.cartridge; }

static bool chosen(void) { return found.hack && (!found.cartridge || rom_preferred(found.hack)); }

bool options_addons_on(int kind) {
	if (kind == LINE_ADDON) return chosen();
	return !found.cartridge || rom_hack_wanted() & 1u << part_of(kind);
}

bool options_addons_rests(int kind) { return !turns() || (kind != LINE_ADDON && !chosen()); }

/* Whether the line as it stands is not what plays now */
static bool waits(int kind) {
	if (!turns()) return false;
	if (kind == LINE_ADDON || !R.layout->hack || !chosen()) return chosen() != (R.layout->hack != NULL);
	return options_addons_on(kind) != !!(R.layout->hack_parts & 1u << part_of(kind));
}

static void part_keep(HackPart part, bool on) {
	char path[600];
	rom_hack_want(part, on);
	snprintf(path, sizeof path, "%s/settings.ini", data_home());
	settings_line_write(path, rom_hack_part_key(part), on ? "on" : "off", options_addon_note());
	platform_persist();
}

bool options_addons_turn(int kind) {
	if (!turns()) return false;
	if (kind == LINE_ADDON) return rom_choice_write(chosen() ? NULL : found.hack);
	part_keep(part_of(kind), !options_addons_on(kind));
	return true;
}

bool options_addons_resets(void) { return turns() && rom_hack_wanted() != HACK_ALL; }

void options_addons_defaults(void) {
	for (int p = 0; p < HACK_PARTS; ++p)
		if (!(rom_hack_wanted() & 1u << p)) part_keep((HackPart)p, true);
}

const char *options_addons_label(int kind) { return waits(kind) ? options_word(OW_NEXT_START) : NULL; }

const char *options_addons_note(int kind) {
	if (!found.hack) return options_word(launcher_here() ? OW_ADDON_MISSING_NOTE : OW_ADDON_PUT_NOTE);
	if (!found.cartridge) return options_word(OW_ADDON_WHOLE_NOTE);
	/* (with the code of the same ROM every one of its characters fits) */
	bool on = options_addons_on(kind);
	if (kind == LINE_ADDON_SPRITES && on == options_addons_on(LINE_ADDON_LAST)) return options_word(on ? OW_SPRITES_ALL_NOTE : OW_SPRITES_NONE_NOTE);
	return options_word((OptionsWord)(OW_ADDON_ON_NOTE + 2 * (kind - LINE_ADDON) + !on));
}

const char *options_addons_word(int kind) {
	static const char *const words[] = { "addon", "sprites", "sounds", "music", "ui", "mechanics" };
	return words[kind - LINE_ADDON];
}
