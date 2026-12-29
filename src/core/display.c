/* display.h. The scale is read by the layout (platform.c's game_canvas,
 * the 3DS's present); the window and smooth motion are the platform's
 * own (P.fullscreen, P.blend), set through it; the GBA's screen's are
 * lcd_frame.c's and lcd_grid.c's. */
#include "display.h"

#include <ctype.h>
#include <stdio.h>
#include <string.h>
#ifdef __EMSCRIPTEN__
#include <emscripten.h>
#endif

#include "game.h"
#include "lean.h"
#include "options_text.h"
#include "platform.h"
#include "settings_line.h"

#ifdef __3DS__
static DisplayScale scale = SCALE_FILL;   /* (the 3DS's auto: its top screen filled) */
#else
static DisplayScale scale = SCALE_AUTO;
#endif

static const char *const keys[SCALE_COUNT] = { "auto", "whole", "fill", "stretch" };
/* (interframe_blending's words, LcdBlend's order; mGBA's mix and mix_smart read too) */
static const char *const blends[LCD_BLEND_COUNT] = { "off", "simple", "smart", "lcd_ghosting", "lcd_ghosting_fast" };
/* (colour_correction's, LcdColour's order: the shaders' names) */
static const char *const colours[LCD_COLOUR_COUNT] = { "off", "gba", "vba", "nds", "psp" };

DisplayScale display_scale(void) { return scale; }

DisplayScale display_scale_default(void) {
#ifdef __3DS__
	return SCALE_FILL;
#else
	return SCALE_AUTO;
#endif
}

DisplayScale display_scale_read(const char *word) {
	for (int s = 0; s < SCALE_COUNT; ++s)
		if (!strcmp(word, keys[s])) return (DisplayScale)s;
	/* (integer scaling, as Options says it and emulators do) */
	return !strcmp(word, "integer") ? SCALE_WHOLE : SCALE_AUTO;
}

static bool yes(const char *val) { return !strcmp(val, "on") || !strcmp(val, "yes") || !strcmp(val, "1"); }

/* (the 3DS's auto is its fill) */
static void set(DisplayScale s) {
#ifdef __3DS__
	if (s == SCALE_AUTO) s = SCALE_FILL;
#endif
	scale = s;
}

static LcdBlend blend_read(const char *word) {
	for (int b = 0; b < LCD_BLEND_COUNT; ++b)
		if (!strcmp(word, blends[b])) return (LcdBlend)b;
	return !strcmp(word, "mix") ? LCD_BLEND_SIMPLE : !strcmp(word, "mix_smart") ? LCD_BLEND_SMART : LCD_BLEND_OFF;
}

/* (in either case, as mGBA spells GBA; ds for nds, and on for gba, the
 * one there was first) */
static LcdColour colour_read(const char *word) {
	char low[8];
	size_t n = strlen(word);
	if (n >= sizeof low) return LCD_COLOUR_OFF;
	for (size_t i = 0; i <= n; ++i) low[i] = (char)tolower((unsigned char)word[i]);
	for (int c = 0; c < LCD_COLOUR_COUNT; ++c)
		if (!strcmp(low, colours[c])) return (LcdColour)c;
	return !strcmp(low, "ds") ? LCD_COLOUR_NDS : yes(low) ? LCD_COLOUR_GBA : LCD_COLOUR_OFF;
}

/* The GBA's screen's lines (the command line's, which settings.ini's leave
 * as they set them: `forced`, a bit each) */
enum { LCD_KEYS = 4 };
static const char *const lcd_keys[LCD_KEYS] = { "colour_correction", "interframe_blending", "lcd3x", "second_screen_filter" };
static unsigned forced;
static bool second_filter;

static bool lcd_setting(const char *key, const char *val) {
	int k = 0;
	while (k < LCD_KEYS && strcmp(key, lcd_keys[k])) ++k;
	/* (as mGBA spells it) */
	if (!strcmp(key, "color_correction")) k = 0;
	if (k == LCD_KEYS) return false;
	if (forced & 1u << k) return true;
	if (k == 0) lcd_set_colour(colour_read(val));
	else if (k == 1) lcd_set_blend(blend_read(val));
	else if (k == 2) lcd_set_grid(yes(val));
	/* (kept where no second screen is there now: it may come later) */
	else second_filter = yes(val);
	return true;
}

/* settings.ini's depth_lighting (docs/engine/voxel.md): on or off, and a dev's debug */
static int voxel =
#ifdef __3DS__
	DISPLAY_VOXEL_ON;   /* (the 3DS's 3D depth on as it comes: the owner's call, 2026-11-14) */
#else
	DISPLAY_VOXEL_OFF;
#endif
static bool voxel_forced;
static int voxel_read(const char *val) { return !strcmp(val, "debug") ? DISPLAY_VOXEL_DEBUG : yes(val) ? DISPLAY_VOXEL_ON : DISPLAY_VOXEL_OFF; }

int display_voxel(void) { return display_has_voxel() ? voxel : DISPLAY_VOXEL_OFF; }

static bool film, film_hud;
bool display_film(void) { return film; }
bool display_film_bare(void) { return film && !film_hud; }

bool display_has_stereo(void) {
#ifdef __3DS__
	return true;
#else
	return false;
#endif
}

bool display_stereo(void) { return display_has_stereo() && voxel != DISPLAY_VOXEL_OFF; }

bool display_depth_default(void) { return display_has_stereo(); }

/* (the 3DS's its own key: an older build wrote depth_lighting = off into
 * every settings.ini, the 3DS's too, where no line could set it) */
const char *display_depth_key(void) { return display_has_stereo() ? "depth_3d" : "depth_lighting"; }

bool display_has_voxel(void) {
#if defined(__3DS__) || defined(__vita__) || defined(__PSP__)
	return false;
#else
	return true;
#endif
}

static const char *const jack_key[JACK_COUNT] = { "endless", "bn6", "bn5", "bn4" };
static JackStyle jack;
static bool tilt;

JackStyle display_jack(void) { return jack; }
bool display_has_tilt(void) { return !display_has_stereo() && !LEAN_NO_BATTLE_TILT; }
bool display_tilt(void) { return tilt && display_has_tilt(); }

static bool chips_below, chips_forced;
bool display_has_chips_below(void) { return platform_second_screen_there(); }
bool display_chips_below(void) { return chips_below && display_has_chips_below(); }

static JackStyle read_jack(const char *val) {
	for (int k = 0; k < JACK_COUNT; ++k)
		if (!strcmp(val, jack_key[k])) return (JackStyle)k;
	return JACK_ENDLESS;
}

bool display_setting(const char *key, const char *val) {
	if (!strcmp(key, "smooth_motion")) P.blend = yes(val);
	else if (!strcmp(key, "screen")) set(display_scale_read(val));
	else if (!strcmp(key, "jack_in")) jack = read_jack(val);
	else if (!strcmp(key, "battle_tilt")) tilt = display_has_tilt() && yes(val);
	/* (kept where no second screen is there now: it may come later) */
	else if (!strcmp(key, "chip_select")) chips_below = chips_forced ? chips_below : !strcmp(val, "second");
	/* (voxel: its name in the first builds that had it) */
	else if (display_has_stereo() ? !strcmp(key, "depth_3d") : !strcmp(key, "depth_lighting") || !strcmp(key, "voxel")) {
		if (!voxel_forced) voxel = voxel_read(val);
	} else if (!strcmp(key, "depth_lighting") || !strcmp(key, "voxel") || !strcmp(key, "depth_3d")) {}
	else return lcd_setting(key, val);
	return true;
}

bool display_arg(const char *flag, const char *val) {
	if (!strcmp(flag, "--depth-lighting") || !strcmp(flag, "--voxel")) {
		voxel = voxel_read(val);
		voxel_forced = true;
		return true;
	}
	if (!strcmp(flag, "--chip-select")) {
		chips_below = !strcmp(val, "second");
		chips_forced = true;
		return true;
	}
	if (!strcmp(flag, "--film")) {
		film_hud = !strcmp(val, "hud");
		film = film_hud || yes(val);
		return true;
	}
	static const char *const flags[LCD_KEYS] = { "--colour-correction", "--interframe-blending", "--lcd3x", "--second-filter" };
	for (int k = 0; k < LCD_KEYS; ++k)
		if (!strcmp(flag, flags[k])) {
			forced &= ~(1u << k);
			lcd_setting(lcd_keys[k], val);
			forced |= 1u << k;
			return true;
		}
	return false;
}

bool display_has_scale(void) {
#ifdef __EMSCRIPTEN__
	return false;
#else
	return true;
#endif
}

bool display_has_window(void) {
#ifdef CW_DESKTOP
	return true;
#else
	return false;
#endif
}

bool display_has_smooth(void) {
#ifdef __3DS__
	return false;
#else
	return true;
#endif
}

bool display_has_lcd3x(void) {
#ifdef __3DS__
	return false;
#else
	return true;
#endif
}

bool display_has_second(void) { return platform_second_screen_there(); }

DisplayScale display_scale_next(int dir) {
#ifdef __3DS__
	static const DisplayScale order[] = { SCALE_FILL, SCALE_WHOLE, SCALE_STRETCH };
#else
	static const DisplayScale order[] = { SCALE_AUTO, SCALE_WHOLE, SCALE_FILL, SCALE_STRETCH };
#endif
	int n = (int)(sizeof order / sizeof *order), at = 0;
	for (int i = 0; i < n; ++i)
		if (order[i] == scale) at = i;
	return order[(at + n + (dir < 0 ? -1 : 1)) % n];
}

/* settings.ini's `key` set to `value`, and the files kept */
static void keep(const char *key, const char *value, const char *note) {
	char path[600];
	snprintf(path, sizeof path, "%s/settings.ini", g_data_dir);
	settings_line_write(path, key, value, note);
	platform_persist();
}

void display_jack_keep(JackStyle style) {
	jack = (unsigned)style < JACK_COUNT ? style : JACK_ENDLESS;
	keep("jack_in", jack_key[jack], options_jack_note());
}

void display_tilt_keep(bool on) {
	if (!display_has_tilt()) return;
	tilt = on;
	keep("battle_tilt", on ? "on" : "off", options_tilt_note());
}

void display_chips_below_keep(bool on) {
	chips_below = on;
	keep("chip_select", on ? "second" : "main", options_chips_note());
}

void display_scale_use(DisplayScale s) {
	set(s);
	platform_relayout();
}

void display_scale_keep(DisplayScale s) {
	display_scale_use(s);
	keep("screen", keys[scale], options_screen_note());
}

void display_fullscreen_keep(bool on) {
	platform_set_fullscreen(on);
	keep("fullscreen", on ? "on" : "off", options_fullscreen_note());
}

void display_smooth_keep(bool on, bool tell_page) {
	platform_set_smooth(on);
	keep("smooth_motion", on ? "on" : "off", options_smooth_note());
#ifdef __EMSCRIPTEN__
	if (tell_page) emscripten_run_script(on ? "if (Module.cwSmooth) Module.cwSmooth(true);" : "if (Module.cwSmooth) Module.cwSmooth(false);");
#else
	(void)tell_page;
#endif
}

LcdColour display_colour_next(int dir) { return (LcdColour)((lcd_colour() + LCD_COLOUR_COUNT + (dir < 0 ? -1 : 1)) % LCD_COLOUR_COUNT); }

const char *display_colour_word(LcdColour c) { return colours[(unsigned)c < LCD_COLOUR_COUNT ? c : LCD_COLOUR_OFF]; }

void display_colour_keep(LcdColour c) {
	lcd_set_colour(c);
	keep("colour_correction", colours[lcd_colour()], options_colour_note());
}

LcdBlend display_blend_next(int dir) { return (LcdBlend)((lcd_blend() + LCD_BLEND_COUNT + (dir < 0 ? -1 : 1)) % LCD_BLEND_COUNT); }

void display_blend_keep(LcdBlend b) {
	lcd_set_blend(b);
	keep("interframe_blending", blends[lcd_blend()], options_blend_note());
}

void display_voxel_keep(bool on) {
	voxel = on && (display_has_voxel() || display_has_stereo()) ? DISPLAY_VOXEL_ON : DISPLAY_VOXEL_OFF;
	keep(display_depth_key(), voxel ? "on" : "off", options_voxel_note());
}

void display_lcd3x_keep(bool on) {
	lcd_set_grid(on);
	keep("lcd3x", lcd_grid() ? "on" : "off", options_lcd3x_note());
}

bool display_second_filter(void) { return second_filter; }

void display_second_keep(bool on) {
	second_filter = on;
	keep("second_screen_filter", on ? "on" : "off", options_filter_note());
}

#ifdef __EMSCRIPTEN__
/* The page's Smooth motion button (web/play/app.js): set here as Options sets it. */
void cw_set_smooth(int on);
EMSCRIPTEN_KEEPALIVE void cw_set_smooth(int on) { display_smooth_keep(on != 0, false); }
#endif

int display_fullscreen_kept(const char *data_dir) {
	char path[600], val[16];
	snprintf(path, sizeof path, "%s/settings.ini", data_dir);
	if (!settings_line_read(path, "fullscreen", val, sizeof val)) return -1;
	return yes(val) ? 1 : 0;
}
