/* Options' picture (options_state.h), in BN6's PET screens' look
 * (pet_look.h): the band named Options (Accessibility on its page), the page's lines in a
 * window whose band names the page between the Library's green arrows,
 * three rows at a time; under them the note on the line under the cursor
 * in KeyItem's information box and, on the Display page, the scene
 * (options_scene.h) beside it, Valhalla's list, description and picture
 * (docs/engine/settings-screens.md); START's question, or Return to
 * title's, in the box with BN6's Yes and No. Where a tap lands on them. Drawing changes nothing. */
#include "options.h"

#include <stdio.h>
#include <string.h>

#include "analytics.h"
#include "analytics_ask.h"
#include "analytics_text.h"
#include "controls.h"
#include "display.h"
#include "fast_forward.h"
#include "feel_out.h"
#include "field_buttons.h"
#include "game.h"
#include "options_colours.h"
#include "options_news.h"
#include "options_scene.h"
#include "options_state.h"
#include "options_text.h"
#include "pet_panel.h"
#include "sound_heard.h"
#include "touch.h"
#include "update.h"
#include "update_text.h"

/* where it draws, from the picture's corner: the list's window, its band
 * (the page's name) and rows; under it the note and the scene */
#define TABS_Y    19
#define WIN_X     7
#define WIN_Y     (TABS_Y + LOOK_PILL_H + 3)
#define WIN_W     (CORE_W - 14)
#define ROW_H     13
#define ROW_Y     (WIN_Y + LOOK_FRAME + 2)
#define WIN_H     (OPTIONS_ROWS * ROW_H + 12)
#define LABEL_X   22
#define VALUE_R   (CORE_W - 32)   /* a value's right edge, the chevron after it */
#define BOX_Y     (WIN_Y + WIN_H + 3)
#define BOX_H     (CORE_H - 6 - BOX_Y)
#define SCENE_W   106             /* the scene's slot, where KeyItem's box holds its tag */
#define TABS_L    (WIN_X + LOOK_TABS_IN)   /* the tabs' row, between the arrows (look_tabs') */
#define TABS_R    (WIN_X + WIN_W - LOOK_TABS_IN)

/* KeyItem's information box across the foot, the scene in its left on the
 * Display page (where KeyItem's tag stands), Colour filter's colours on its
 * lines */
static SettingBox info_box(int x0, int y0) {
	int kind = options_line_kind();
	int picture = O.page == PAGE_DISPLAY ? SCENE_W : options_assist_colours(kind) && !O.asking ? OPTIONS_COLOURS_W : 0;
	return (SettingBox){ .x = x0 + WIN_X, .y = y0 + BOX_Y, .w = WIN_W, .h = BOX_H, .picture = picture,
		.resets = !O.asking && options_page_resets(), .label = kind >= LINE_ASSIST ? options_assist_label(kind) : options_line_crosses(kind) ? options_cross_label(kind) : kind >= LINE_ADDON ? options_addons_label(kind) : NULL };
}

static const char *page_word(int page) {
	static const OptionsWord names[PAGE_COUNT] = { OW_DISPLAY, OW_AUDIO, OW_ACCESS, OW_GAME };
	return options_word(names[page]);
}

static const char *const *page_words(void) {
	static const char *names[PAGE_COUNT];
	for (int p = 0; p < PAGE_COUNT; ++p) names[p] = page_word(p);
	return names;
}

int options_tap(int x, int y) {
	SettingBox box = info_box(0, 0);
	switch (setting_box_tap(&box, x, y, O.asking)) {
	case BOX_YES: return TAP_YES;
	case BOX_NO: return TAP_NO;
	case BOX_DEFAULT: return TAP_DEFAULT;
	default: if (O.asking) return TAP_NONE;
	}
	/* (the Add-ons and the Mods pages have none, their own title in the place) */
	const bool mods = O.page == PAGE_MODS;
	if (O.page >= PAGE_COUNT && !mods && y < ROW_Y - 2) return TAP_NONE;
	/* (the tabs' row: an arrow's end turns a page, a tab shows its own) */
	if (y >= TABS_Y - 2 && y < TABS_Y + LOOK_PILL_H + 2 && x >= WIN_X && x < WIN_X + WIN_W)
		return x < TABS_L ? TAP_PREV : x >= TABS_R ? TAP_NEXT : TAP_PAGE - look_tab_at(WIN_W, mods ? OPTIONS_CROSS_TABS : PAGE_COUNT, mods ? options_cross_tabs() : page_words(), x - WIN_X);
	int kinds[LINES_MAX], n = options_lines(kinds), row = (y - ROW_Y + 2) / ROW_H;
	if (y < ROW_Y - 2 || row >= OPTIONS_ROWS || O.top + row >= n || x < WIN_X || x >= WIN_X + WIN_W) return TAP_NONE;
	return O.top + row;
}

static const char *sound_word(void) {
	static const OptionsWord filters[SOUND_FILTER_COUNT] = { OW_GBA, OW_SOFT, OW_MGBA };
	return options_word(filters[sound_filter()]);
}

/* the colour correction's words and notes, by LcdColour */
static const OptionsWord colour_words[LCD_COLOUR_COUNT] = { OW_OFF, OW_GBA, OW_VBA, OW_NDS, OW_PSP };
static const OptionsWord colour_notes[LCD_COLOUR_COUNT] = { OW_COLOUR_OFF_NOTE, OW_COLOUR_GBA_NOTE, OW_COLOUR_VBA_NOTE, OW_COLOUR_NDS_NOTE,
	OW_COLOUR_PSP_NOTE };

/* an On/Off line's value (1 on, 0 off), -1 for any other line */
static int switched(int kind) {
	switch (kind) {
	case LINE_FULLSCREEN: return P.fullscreen;
	case LINE_SMOOTH: return P.blend;
	case LINE_LCD3X: return lcd_grid();
	case LINE_SECOND: return display_second_filter();
	case LINE_TILT: return display_tilt();
	case LINE_VOXEL: return display_voxel() || display_stereo();
	case LINE_TRIGGERS: return feel_triggers();
	case LINE_UPDATES: return update_on();
	case LINE_DISCORD: return options_discord_on();
	default: return kind >= LINE_ADDON && kind <= LINE_ADDON_LAST ? options_addons_on(kind) : -1;
	}
}

/* a turned line's value on the Display page: the jack-in's, the scale's, the chip window's, the GBA's screen's; NULL for any other line */
static const char *display_word(int kind) {
	static const OptionsWord style[JACK_COUNT] = { OW_ENDLESS, OW_BN6, OW_BN5, OW_BN4 };
	switch (kind) {
	case LINE_JACK: return options_word(style[display_jack()]);
	case LINE_SCALE: return options_word((OptionsWord)(OW_AUTO + display_scale()));
	case LINE_CHIPS: return options_word(display_chips_below() ? OW_SECOND : OW_MAIN);
	case LINE_COLOUR: return options_word(colour_words[lcd_colour()]);
	case LINE_BLEND: return options_word(lcd_blend() == LCD_BLEND_OFF ? OW_OFF : (OptionsWord)(OW_SIMPLE + lcd_blend() - LCD_BLEND_SIMPLE));
	default: return NULL;
	}
}

/* a turned line's value: an On/Off line's, the Display page's own, the music's, the effects', the output's, BN5's music's,
 * fast forward's, the vibration's, the touch controls', the run's, A's reach, the sound's; the Accessibility page's */
static const char *value_word(int kind) {
	if (kind >= LINE_ASSIST) return options_assist_value(kind);
	const char *named = options_line_crosses(kind) ? options_cross_value(kind) : kind >= LINE_ADDON ? options_addons_value(kind) : NULL;
	if (named) return named;
	int on = switched(kind);
	if (on >= 0) return options_word(on ? OW_ON : OW_OFF);
	const char *display = display_word(kind);
	if (display) return display;
	switch (kind) {
	case LINE_MUSIC: return options_level_word(sound_heard_music());
	case LINE_EFFECTS: return options_level_word(sound_heard_effects());
	case LINE_OUTPUT: return options_word((OptionsWord)(OW_SPEAKERS + sound_output()));
	case LINE_BN5_MUSIC: return options_word(options_bn5_gba() ? OW_GBA : OW_NDS);
	case LINE_FAST: return fast_speed() > FAST_OFF ? fast_speed_word(fast_speed()) : options_word(OW_OFF);
	case LINE_VIBRATION: return options_word(feel_level() == FEEL_OFF ? OW_OFF : (OptionsWord)(OW_WEAK + feel_level() - FEEL_WEAK));
	case LINE_TOUCH: return options_word(touch_off() ? OW_OFF : OW_AUTO);
	case LINE_RUN: return options_word(run_always() ? OW_ALWAYS : OW_HOLD_B);
	case LINE_REACH: return options_word(reach_wide() ? OW_WIDE : OW_BN6);
	case LINE_OP_HUD: return options_word(realop_hud_simple() ? OW_SIMPLE : OW_DETAILED);
	default: return sound_word();
	}
}

/* the update's line: "Update to 0.22.0" */
static const char *update_name(void) {
	static char s[48];
	snprintf(s, sizeof s, "%s %s", update_word(UW_GET), update_version());
	return s;
}

/* ... its value: the download's share in, or its failure (none else) */
static const char *update_value(void) {
	static char s[8];
	if (update_state() == UPDATE_FAILED) return update_word(UW_FAILED);
	if (update_state() == UPDATE_DOWNLOADED) return update_word(UW_DEB_VALUE);
	if (update_state() != UPDATE_GETTING && update_state() != UPDATE_READY) return NULL;
	snprintf(s, sizeof s, "%d%%", update_percent());
	return s;
}

/* a line's name */
static const char *line_name(int kind) {
	static const OptionsWord names[] = { [LINE_CONTROLS] = OW_CONTROLS, [LINE_SHORTCUTS] = OW_SHORTCUTS, [LINE_FULLSCREEN] = OW_FULLSCREEN, [LINE_SCALE] = OW_SCALE,
		[LINE_SMOOTH] = OW_SMOOTH, [LINE_SOUND] = OW_SOUND, [LINE_MUSIC] = OW_MUSIC, [LINE_EFFECTS] = OW_EFFECTS, [LINE_FAST] = OW_FAST,
		[LINE_VIBRATION] = OW_VIBRATION, [LINE_TRIGGERS] = OW_TRIGGERS, [LINE_COLOUR] = OW_COLOUR, [LINE_BLEND] = OW_BLEND, [LINE_LCD3X] = OW_LCD3X, [LINE_SECOND] = OW_FILTER,
		[LINE_OUTPUT] = OW_OUTPUT, [LINE_VOXEL] = OW_VOXEL, [LINE_TILT] = OW_TILT, [LINE_CHIPS] = OW_CHIPS, [LINE_JACK] = OW_JACK,
		[LINE_DISCORD] = OW_DISCORD, [LINE_TOUCH] = OW_TOUCH, [LINE_RUN] = OW_RUN, [LINE_REACH] = OW_REACH, [LINE_BN5_MUSIC] = OW_BN5_MUSIC, [LINE_OP_HUD] = OW_OP_HUD, [LINE_TITLE] = OW_TO_TITLE, [LINE_SAVES] = OW_SAVES, [LINE_ROMS] = OW_ROMS,
		[LINE_ADDONS] = OW_ADDONS, [LINE_MODS] = OW_MODS, [LINE_ADDON] = OW_ADDON, [LINE_ADDON_SPRITES] = OW_SPRITES, [LINE_ADDON_SOUNDS] = OW_SOUNDS, [LINE_ADDON_MUSIC] = OW_MUSIC,
		[LINE_ADDON_UI] = OW_UI, [LINE_ADDON_ENEMIES] = OW_ENEMIES, [LINE_ADDON_CHIPS] = OW_ADDON_CHIPS, [LINE_ADDON_LAST] = OW_CROSSES, [LINE_PATCHES] = OW_PATCHES };
	if (kind >= LINE_ASSIST) return options_assist_name(kind);
	if (options_line_crosses(kind)) return options_cross_name(kind);
	switch (kind) {
	case LINE_STATS: return analytics_word(AW_ROW);
	case LINE_UPDATE: return update_name();
	case LINE_UPDATES: return update_word(UW_ROW);
	case LINE_VOXEL: return options_word(display_has_stereo() ? OW_STEREO : OW_VOXEL);
	default: return options_word(names[kind]);
	}
}

/* a line whose value has no say where the game is now */
static bool rests(int kind) {
	return kind >= LINE_ASSIST ? options_assist_rests(kind) : kind >= LINE_ADDON && !options_line_crosses(kind) && options_addons_rests(kind);
}

void options_describe(FILE *f) {
	static const char *const lines[] = { [LINE_CONTROLS] = "controls", [LINE_SHORTCUTS] = "shortcuts", [LINE_STATS] = "statistics", [LINE_UPDATE] = "update",
		[LINE_FULLSCREEN] = "fullscreen", [LINE_SCALE] = "scale", [LINE_SMOOTH] = "smooth", [LINE_SOUND] = "sound", [LINE_MUSIC] = "music",
		[LINE_EFFECTS] = "effects", [LINE_FAST] = "fast", [LINE_VIBRATION] = "vibration", [LINE_TRIGGERS] = "triggers", [LINE_COLOUR] = "colour",
		[LINE_BLEND] = "blend", [LINE_LCD3X] = "lcd3x", [LINE_SECOND] = "second", [LINE_OUTPUT] = "output", [LINE_VOXEL] = "depth", [LINE_TILT] = "tilt", [LINE_CHIPS] = "chips", [LINE_JACK] = "jackin", [LINE_UPDATES] = "updates",
		[LINE_DISCORD] = "discord", [LINE_TOUCH] = "touch", [LINE_RUN] = "run", [LINE_REACH] = "reach", [LINE_BN5_MUSIC] = "bn5music", [LINE_OP_HUD] = "ophud", [LINE_TITLE] = "title", [LINE_SAVES] = "saves", [LINE_ROMS] = "roms", [LINE_ADDONS] = "addons", [LINE_MODS] = "mods" };
	analytics_ask_describe(f);
	news_box_describe(f);
	controls_describe(f);
	shortcuts_describe(f);
	if (navi_log_shown()) { navi_log_describe(f); return; }
	if (!O.open) return;
	int kind = options_line_kind();
	const char *value = options_line_turns(kind) || options_line_crosses(kind) ? value_word(kind) : kind == LINE_PATCHES ? options_addons_value(kind) : kind == LINE_STATS ? analytics_word(analytics_consent() == ANALYTICS_ON ? AW_ON : AW_OFF) : "-";
	fprintf(f, "line %s\nvalue %s\n", kind >= LINE_ASSIST ? options_assist_word(kind) : options_line_crosses(kind) ? options_cross_word(kind) : kind >= LINE_ADDON ? options_addons_word(kind) : lines[kind], value);
	if (kind >= LINE_ADDON) fprintf(f, "rests %s\n", rests(kind) ? "yes" : "no");
	if (O.page >= PAGE_COUNT) fprintf(f, "nextstart %s\n", (options_line_crosses(kind) ? options_cross_label(kind) : options_addons_label(kind)) ? "yes" : "no");
	if (O.asking) fprintf(f, "defaults %s\n", O.yes ? "yes" : "no");
}

/* a line: its name, its value at the right between the PET's arrows, or
 * a screen's chevron (Controls, Shortcuts, Statistics, the update where A does something) */
static void line_draw(int x0, int y, int kind, bool on) {
	const char *name = line_name(kind);
	/* (BN6's lists keep a line's colour under the cursor: the arrow alone says where it is) */
	look_text(x0 + LABEL_X, y, name, LOOK_TEXT, LOOK_SHADE, TEXT_LEFT);
	if (on) look_cursor(x0 + 10, y + 2);
	if (options_line_turns(kind)) { setting_value_draw(x0 + VALUE_R, y, value_word(kind), rests(kind)); return; }
	const char *value = kind == LINE_STATS ? analytics_word(analytics_consent() == ANALYTICS_ON ? AW_ON : AW_OFF) :
		kind == LINE_UPDATE ? update_value() : kind == LINE_PATCHES ? options_addons_value(kind) :
		options_line_crosses(kind) ? options_cross_value(kind) : NULL;
	if (value) look_text(x0 + VALUE_R - look_text_width(value), y, value, LOOK_EDGE_HI, LOOK_SHADE, TEXT_LEFT);
	bool chevron = kind != LINE_UPDATE || update_way() == UPDATE_WAY_INSTALL || update_way() == UPDATE_WAY_PAGE || update_way() == UPDATE_WAY_DEB;
	if (chevron) look_pointer(x0 + VALUE_R + 6, y + 1, 3, false, on ? LOOK_GOLD : LOOK_DIM);
}

/* the update's note: what A does, by how this copy updates, or how the
 * download goes */
static const char *update_note(void) {
	static const UpdateWord ways[] = { [UPDATE_WAY_NONE] = UW_RELEASES_NOTE, [UPDATE_WAY_INSTALL] = UW_INSTALL_NOTE,
		[UPDATE_WAY_PAGE] = UW_PAGE_NOTE, [UPDATE_WAY_RELEASES] = UW_RELEASES_NOTE, [UPDATE_WAY_ITCH] = UW_ITCH_NOTE,
		[UPDATE_WAY_STORE] = UW_STORE_NOTE, [UPDATE_WAY_DEB] = UW_DEB_NOTE };
	UpdateState s = update_state();
	/* (the 3DS's .3dsx: the game closes, and the player starts it again) */
	bool again = update_way() != UPDATE_WAY_INSTALL || update_starts_again();
	if (s == UPDATE_FAILED) return update_word(UW_FAILED_NOTE);
	if (s == UPDATE_DOWNLOADED) return update_word(UW_DEB_LINE);
	if (s == UPDATE_GETTING && update_way() == UPDATE_WAY_DEB) return update_word(UW_DEB_HIDDEN);
	/* (found again after the last one did not go in) */
	if (s == UPDATE_FOUND && !strcmp(update_missed(), update_version())) return update_word(UW_MISSED_NOTE);
	if (s == UPDATE_GETTING || (s == UPDATE_READY && !again)) return update_word(again ? UW_GETTING_NOTE : UW_GETTING_END_NOTE);
	return update_word(s == UPDATE_READY ? UW_READY_NOTE : again ? ways[update_way()] : UW_INSTALL_END_NOTE);
}

/* the Display page's lines' notes */
static const char *display_note(int kind) {
	switch (kind) {
	case LINE_FULLSCREEN: return options_word(P.fullscreen ? OW_FULLSCREEN_ON_NOTE : OW_FULLSCREEN_OFF_NOTE);
	case LINE_SCALE: return options_word((OptionsWord)(OW_AUTO_NOTE + display_scale()));
	case LINE_SMOOTH: return options_word(P.blend ? OW_SMOOTH_ON_NOTE : OW_SMOOTH_OFF_NOTE);
	case LINE_COLOUR: return options_word(colour_notes[lcd_colour()]);
	case LINE_BLEND: return options_word((OptionsWord)(OW_BLEND_OFF_NOTE + lcd_blend()));
	case LINE_LCD3X: return options_word(lcd_grid() ? OW_LCD3X_ON_NOTE : OW_LCD3X_OFF_NOTE);
	case LINE_SECOND: return options_word(!display_second_filter() ? OW_FILTER_OFF_NOTE : display_has_lcd3x() ? OW_FILTER_ON_NOTE : OW_FILTER_COLOUR_NOTE);
	case LINE_JACK: return options_word((OptionsWord)(OW_ENDLESS_NOTE + display_jack()));
	case LINE_TILT: return options_word(OW_TILT_NOTE);
	case LINE_CHIPS: return options_word(display_chips_below() ? OW_CHIPS_SECOND_NOTE : OW_CHIPS_MAIN_NOTE);
	case LINE_VOXEL:
		if (display_has_stereo()) return options_word(display_stereo() ? OW_STEREO_ON_NOTE : OW_STEREO_OFF_NOTE);
		return options_word(display_voxel() ? OW_VOXEL_ON_NOTE : OW_VOXEL_OFF_NOTE);
	default: return "";
	}
}

/* Music's or Effects' note: at the game's own level, under it, or off */
static OptionsWord level_note(int level, OptionsWord full, OptionsWord low, OptionsWord off) {
	return level >= SOUND_LEVELS ? full : level > 0 ? low : off;
}

/* the Run, A's reach or Real-Op HUD line's note (field_buttons.h) */
static const char *field_note(int kind) {
	if (kind == LINE_RUN) return options_word(run_always() ? OW_RUN_ALWAYS_NOTE : OW_RUN_HOLD_NOTE);
	if (kind == LINE_OP_HUD) return options_word(realop_hud_simple() ? OW_OP_HUD_SIMPLE_NOTE : OW_OP_HUD_DETAILED_NOTE);
	return options_word(reach_wide() ? OW_REACH_WIDE_NOTE : OW_REACH_BN6_NOTE);
}

static const char *audio_note(int kind) {
	switch (kind) {
	case LINE_SOUND: return options_word(sound_filter() == SOUND_MGBA ? OW_MGBA_NOTE : sound_filter() == SOUND_SOFT ? OW_SOFT_NOTE : OW_GBA_NOTE);
	case LINE_OUTPUT: return options_word((OptionsWord)(OW_SPEAKERS_NOTE + sound_output()));
	case LINE_BN5_MUSIC: return options_word(options_bn5_gba() ? OW_BN5_GBA_NOTE : OW_BN5_DS_NOTE);
	case LINE_MUSIC: return options_word(level_note(sound_heard_music(), OW_MUSIC_ON_NOTE, OW_MUSIC_LOW_NOTE, OW_MUSIC_OFF_NOTE));
	case LINE_EFFECTS: return options_word(level_note(sound_heard_effects(), OW_EFFECTS_ON_NOTE, OW_EFFECTS_LOW_NOTE, OW_EFFECTS_OFF_NOTE));
	case LINE_VIBRATION: return options_word(feel_level() == FEEL_OFF ? OW_VIBRATION_OFF_NOTE : OW_VIBRATION_ON_NOTE);
	case LINE_TRIGGERS: return options_word(feel_triggers() ? OW_TRIGGERS_ON_NOTE : OW_TRIGGERS_OFF_NOTE);
	default: return NULL;
	}
}

static const char *note_words(int kind) {
	if (kind >= LINE_ASSIST) return options_assist_note(kind);
	if (options_line_crosses(kind)) return options_cross_note(kind);
	if (kind >= LINE_ADDON) return options_addons_note(kind);
	const char *audio = audio_note(kind);
	if (audio) return audio;
	switch (kind) {
	case LINE_CONTROLS: return options_word(OW_CONTROLS_NOTE);
	case LINE_SHORTCUTS: return options_word(OW_SHORTCUTS_NOTE);
	case LINE_STATS: return analytics_word(AW_ROW_NOTE);
	case LINE_UPDATE: return update_note();
	case LINE_UPDATES: return update_word(update_on() ? UW_ON_NOTE : UW_OFF_NOTE);
	case LINE_FAST: return options_word(fast_speed() > FAST_OFF ? OW_FAST_ON_NOTE : OW_FAST_OFF_NOTE);
	case LINE_TOUCH: return options_word(touch_off() ? OW_TOUCH_OFF_NOTE : OW_TOUCH_AUTO_NOTE);
	case LINE_RUN:
	case LINE_REACH:
	case LINE_OP_HUD: return field_note(kind);
	case LINE_DISCORD: return options_word(options_discord_on() ? OW_DISCORD_ON_NOTE : OW_DISCORD_OFF_NOTE);
	case LINE_TITLE: return options_word(OW_TO_TITLE_NOTE);
	case LINE_SAVES: return options_word(OW_SAVES_NOTE);
	case LINE_ROMS: return options_word(OW_ROMS_NOTE);
	case LINE_ADDONS: return options_word(OW_ADDONS_NOTE);
	case LINE_MODS: return options_word(OW_MODS_NOTE);
	default: return display_note(kind);
	}
}

/* the pages' tabs over the list, STATUS's pills, the page shown NaviCust's
 * green RUN! (as the gate's buttons and SAVES' are, the one under the
 * cursor lit), each named in a screen's heavy capitals; the Library's
 * green arrows at the row's ends with L and R in a hint's small capitals
 * (Valhalla's tab row and its Q and E: docs/engine/settings-screens.md) */
static void tabs_draw(int x0, int y0) {
	if (O.page < PAGE_COUNT) { look_tabs(x0 + WIN_X, y0 + TABS_Y, WIN_W, PAGE_COUNT, O.page, page_words()); return; }
	if (O.page == PAGE_MODS) { look_tabs(x0 + WIN_X, y0 + TABS_Y, WIN_W, OPTIONS_CROSS_TABS, options_cross_tab(), options_cross_tabs()); return; }
	/* (the Add-ons page and a character's own are none of them: the add-on's name or his, no arrows) */
	const char *name = O.page == PAGE_MOD ? options_cross_title() : options_addons_title();
	int w = look_title_width(name) + 16, x = x0 + WIN_X + (WIN_W - w) / 2;
	look_button(x, y0 + TABS_Y, w - 1, LOOK_PILL_H - 1);
	look_title(x + 8, y0 + TABS_Y + 4, name, LOOK_PAGE);
}

/* the pages' tabs, then the page's lines in their window */
static void list_draw(int x0, int y0) {
	int kinds[LINES_MAX], n = options_lines(kinds), wy = y0 + WIN_Y;
	tabs_draw(x0, y0);
	look_window(x0 + WIN_X, wy, WIN_W, WIN_H, 0, true);
	for (int i = 0; i < OPTIONS_ROWS && O.top + i < n; ++i) line_draw(x0, y0 + ROW_Y + i * ROW_H, kinds[O.top + i], O.top + i == O.at[O.page]);
	look_scroll((SDL_Rect){ x0 + WIN_X, wy, WIN_W, WIN_H }, 0, O.top, OPTIONS_ROWS, n);
}

/* the information box: the note on the cursor's line, or START's question */
static void box_draw(int x0, int y0) {
	static const OptionsWord asks[PAGE_ALL] = { OW_ASK_DISPLAY, OW_ASK_AUDIO, OW_ASK_ACCESS, OW_ASK_GAME, OW_ASK_ADDONS, OW_ASK_ADDONS, OW_ASK_ADDONS };   /* (the Mods pages ask nothing) */
	SettingBox b = info_box(x0, y0);
	setting_box_draw(&b);
	/* (the scene in STATUS's slot, the box's height, beside the page) */
	if (b.picture) {
		SDL_Rect field = look_slot(b.x + 2, b.y + 2, b.picture, b.h - 5);
		if (O.page == PAGE_DISPLAY) options_scene_draw(field);
		else options_colours_draw(field);
	}
	if (!O.asking) { setting_box_note(&b, note_words(options_line_kind())); return; }
	/* (Return to title's says where the run goes on from, as the quit prompt does) */
	char leaving[96];
	if (O.leaving) options_title_ask(leaving, sizeof leaving, emu_title_where());
	setting_box_ask(&b, O.leaving ? leaving : options_word(asks[O.page]), O.yes);
}

static void options_panel_draw(void) {
	int x0 = P.core_x, y0 = P.core_y;
	uint64_t part = frame_part_begin();
	options_scene_grab();
	frame_part_end("options: the scene", part);
	part = frame_part_begin();
	/* (its tab holds six letters, the band the whole word) */
	pet_panel_draw(x0, y0, options_word(O.page == PAGE_ACCESS ? OW_ACCESSIBILITY : O.page == PAGE_ADDONS ? OW_ADDONS : O.page == PAGE_MODS || O.page == PAGE_MOD ? OW_MODS : OW_TITLE));
	frame_part_end("options: the panel", part);
	part = frame_part_begin();
	list_draw(x0, y0);
	frame_part_end("options: the list", part);
	part = frame_part_begin();
	box_draw(x0, y0);
	look_fade_in(x0, y0, CORE_W, CORE_H, O.t);
	frame_part_end("options: the box", part);
}

/* the question over all, else a screen over Options, else it */
void options_own_draw(void) {
	if (analytics_ask_shown()) analytics_ask_draw();
	else if (news_box_shown()) news_box_draw();
	else if (controls_shown()) controls_draw();
	else if (shortcuts_shown()) shortcuts_draw();
	else if (navi_log_shown()) navi_log_draw();
	else if (O.open) options_panel_draw();
}
