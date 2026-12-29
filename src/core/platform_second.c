/* The second screen's part of platform.h (issue #9; its panels, src/second/):
 * drawn into memory where it is shown, the 3DS's bottom screen and
 * Android's second display, and for --second-shot on any build. With
 * CYBERWORLD_SECOND_KEPT set a computer draws it as the 3DS does, at its
 * pace into the same memory each time, and a shot shows that memory: what
 * was left standing there, or not drawn in time, is seen without a 3DS. */
#include "platform_second.h"

#include <stdlib.h>
#include <string.h>

#include "gfx.h"
#include "platform.h"
#include "present_3ds.h"
#include "second_android.h"

#ifdef __3DS__
#include <3ds.h>
#endif

/* (its draws' time for the frame log: platform_second_parts) */
static uint64_t part_second;
static int part_seconds;

int platform_second_parts(uint64_t *ticks) {
	int n = part_seconds;
	*ticks = part_second;
	part_second = 0;
	part_seconds = 0;
	return n;
}

static SecondScreen second;
/* (the 3DS's bottom screen draws into the same memory each time, which
 * the GPU copies from and leaves as it was; Android's is turned to Java's
 * byte order in place, a shot's is new) */
static bool drawing_kept;

bool platform_second_screen_kept(void) { return drawing_kept; }

static SecondChanged second_changed;
static bool second_soon;   /* a draw at the next frame (platform_second_screen_soon) */
static bool drawn;         /* a picture drawn there yet */
static uint64_t drawn_at;  /* ... at this frame, the last */
static unsigned drawn_look;   /* the GBA's screen it was drawn in (gfx_memory_look) */

void platform_second_screen_soon(void) { second_soon = true; }
int platform_second_screen_still(void) { return drawn ? (int)(P.frame - drawn_at) : -1; }
int platform_second_screen_look(bool *lcd3x) { *lcd3x = drawn_look & 1; return (int)(drawn_look >> 1); }

static bool look_turned(void) { return drawn && drawn_look != gfx_memory_look(); }
/* Whether a draw is due at once: asked for, or its look turned in Options */
static bool second_wanted(void) { return second_soon || look_turned(); }

/* ... or at this frame, the pace's, with a picture that changed since the
 * last (or a second old: Android makes its display's window again after the
 * screen was off). A battle's or the folder's panel changes as rarely as the
 * game's state does, and its draw then costs nothing, nor the copy to the
 * screen. */
static bool second_due(unsigned pace) {
	if (second_wanted()) return true;
	if (P.frame % pace) return false;
	return !second_changed || second_changed() || P.frame - drawn_at >= 60;
}

void platform_second_screen(SecondScreen draw, SecondChanged changed) {
	second = draw;
	second_changed = changed;
	/* (none: black at once, the scene that drew it gone; the title keeps
	 * it dark, where the 3DS had kept the run's last map) */
	if (draw) return;
#if defined(__3DS__)
	present3ds_bottom_show(false);
#elif defined(__ANDROID__)
	second_android_dark();
#endif
}

#if defined(__3DS__) || defined(__ANDROID__)
static int drawn_w, drawn_h;   /* the last picture's size (platform_second_size; a computer gives its shot's) */
#endif

/* The second screen drawn into memory, w x h (RGBA8888, `pitch` bytes a
 * row): whether it holds a picture. (Through the software renderer, and
 * read back, the map took 20 ms on a New 3DS, a frame lost every redraw.) */
static bool draw_second(uint32_t *px, int w, int h, int pitch) {
	if (!second) return false;
#if defined(__3DS__) || defined(__ANDROID__)
	drawn_w = w;
	drawn_h = h;
#endif
	gfx_draw_into(px, w, h, pitch);
	gfx_memory_lcd();
	bool drew = second(w, h);
	gfx_draw_into(NULL, 0, 0, 0);
	return drew;
}

/* (a shot's size: the 3DS's, or an Android display's, --second-size, which
 * says there is a second screen too) */
static int shot_w = SECOND_W, shot_h = SECOND_H;
static bool shot_sized;

void platform_second_shot_size(int w, int h) {
	shot_w = SDL_clamp(w, SECOND_W, SECOND_MAX_W);
	shot_h = SDL_clamp(h, SECOND_H, SECOND_MAX_H);
	shot_sized = true;
}

void platform_second_size(int *w, int *h) {
#if defined(__3DS__) || defined(__ANDROID__)
	*w = drawn_w;
	*h = drawn_h;
#else
	*w = shot_w;
	*h = shot_h;
#endif
}

bool platform_second_screen_there(void) {
#if defined(__3DS__)
	return true;
#elif defined(__ANDROID__)
	return second_android_there();
#else
	return shot_sized;
#endif
}

#if defined(__3DS__)
/* The memory the bottom screen's picture is drawn into each time, and
 * whether it is free now; the picture then put on, or none */
static uint32_t *memory(int *w, int *h, int *pitch) {
	*w = SECOND_W;
	*h = SECOND_H;
	return present3ds_bottom(pitch);
}
static bool memory_free(void) { return present3ds_bottom_free(); }
static void memory_show(bool on) { present3ds_bottom_show(on); }
#elif !defined(__ANDROID__)
/* ... CYBERWORLD_SECOND_KEPT's in its place, of the shot's size: never
 * free without it, nor in two frames on end */
static uint32_t *kept_px;
static bool kept_on;
static uint32_t *memory(int *w, int *h, int *pitch) {
	*w = shot_w;
	*h = shot_h;
	*pitch = shot_w * 4;
	return kept_px;
}
static bool memory_free(void) {
	static bool asked;
	const char *e = asked ? NULL : getenv("CYBERWORLD_SECOND_KEPT");
	if (e && *e && strcmp(e, "0")) kept_px = calloc((size_t)shot_w * (size_t)shot_h, sizeof *kept_px);
	asked = true;
	return kept_px && P.frame - drawn_at > 1;
}
static void memory_show(bool on) { kept_on = on; }
#endif

/* A shot's pixels: drawn for it, or as the kept memory has them */
static bool shot_pixels(uint32_t *px) {
#if !defined(__3DS__) && !defined(__ANDROID__)
	if (kept_px) {
		memcpy(px, kept_px, (size_t)shot_w * (size_t)shot_h * sizeof *px);
		return kept_on;
	}
#endif
	return draw_second(px, shot_w, shot_h, shot_w * 4);
}

bool platform_save_second_screen(const char *path) {
	/* (the picture from the heap for the shot alone: a test's, 1.2 MB) */
	uint32_t *px = calloc((size_t)shot_w * (size_t)shot_h, sizeof *px);
	if (!px) return false;
	bool ok = shot_pixels(px);
	SDL_Surface *s = ok ? SDL_CreateRGBSurfaceWithFormatFrom(px, shot_w, shot_h, 32, shot_w * 4, SDL_PIXELFORMAT_RGBA8888) : NULL;
	ok = s && SDL_SaveBMP(s, path) == 0;
	if (s) SDL_FreeSurface(s);
	free(px);
	return ok;
}

/* A tap on the second screen, kept until taken (platform_second_tap):
 * its pixel and the picture's size, x -1 none */
static int tap_x = -1, tap_y, tap_w, tap_h;

bool platform_second_tap(int *x, int *y, int *w, int *h) {
	if (tap_x < 0) return false;
	*x = tap_x;
	*y = tap_y;
	*w = tap_w;
	*h = tap_h;
	tap_x = -1;
	return true;
}

void platform_second_tap_at(int x, int y, int w, int h) {
	/* (a test's: the shot's size) */
	if (w <= 0 || h <= 0) { w = shot_w; h = shot_h; }
	if (x < 0 || y < 0 || x >= w || y >= h) return;
	tap_x = x;
	tap_y = y;
	tap_w = w;
	tap_h = h;
}

/* The finger on it, kept while it is down: x -1 none */
static int finger_x = -1, finger_y, finger_w, finger_h;

bool platform_second_finger(int *x, int *y, int *w, int *h) {
	if (finger_x < 0) return false;
	*x = finger_x;
	*y = finger_y;
	*w = finger_w;
	*h = finger_h;
	return true;
}

void platform_second_finger_at(int x, int y, int w, int h) {
	if (w <= 0 || h <= 0) { w = shot_w; h = shot_h; }
	finger_x = x < 0 || y < 0 || x >= w || y >= h ? -1 : x;
	finger_y = y;
	finger_w = w;
	finger_h = h;
}

void platform_second_poll(void) {
#if defined(__3DS__)
	/* (the touch panel as SDL's event pump left it: a stylus let go is a
	 * tap where it last was, the panel reading 0, 0 once it is up) */
	touchPosition t;
	hidTouchRead(&t);
	bool now = t.px || t.py;
	if (!now && finger_x >= 0) platform_second_tap_at(finger_x, finger_y, SECOND_W, SECOND_H);
	platform_second_finger_at(now ? t.px : -1, t.py, SECOND_W, SECOND_H);
#elif defined(__ANDROID__)
	/* (the finger first: Java sends the tap before it lifts it, so one let
	 * go since is never seen lifted without its tap) */
	int x, y, w, h;
	if (second_android_finger(&x, &y, &w, &h)) platform_second_finger_at(x, y, w, h);
	else finger_x = -1;
	if (second_android_tap(&x, &y, &w, &h)) platform_second_tap_at(x, y, w, h);
#endif
}

/* The bottom screen's picture, every tenth frame (the pace MegaMan's mark
 * on it pulses), drawn straight into the memory the GPU copies from; the
 * scene calls it as its update begins, where the GBA's frame still runs on
 * its own core and this one would wait for it anyway (drawn with the
 * present, it made that frame late, 2 ms of 3DS time six times a second).
 * Never in two frames on end: the GPU has the memory until the next refresh,
 * and the wait for it lost the second frame. */
void platform_second_screen_draw(void) {
#ifndef __ANDROID__
	if (!memory_free() || !second_due(10)) return;
	int w, h, pitch;
	static uint32_t *kept;
	uint32_t *px = memory(&w, &h, &pitch);
	uint64_t t0 = SDL_GetPerformanceCounter();
	drawing_kept = px && px == kept && !look_turned();
	second_soon = false;
	drawn = true;
	drawn_at = P.frame;
	drawn_look = gfx_memory_look();
	bool on = px && draw_second(px, w, h, pitch);
	kept = on ? px : NULL;
	drawing_kept = false;
	part_second += SDL_GetPerformanceCounter() - t0;
	++part_seconds;
	memory_show(on);
#else
	/* (a display beside the game's, the AYN Thor's lower screen: every
	 * fifth frame, so MegaMan's mark keeps up with his walk, at the size
	 * picked for the display, handed to Java to show; drawn in 0.15 ms and
	 * handed over in 0.1 in the emulator, on a desktop's core) */
	if (!second_due(5)) return;
	int w, h;
	uint32_t *px = second_android_begin(&w, &h);
	if (!px) return;   /* (what was asked for is drawn once Java has copied the last) */
	second_soon = false;
	drawn = true;
	drawn_at = P.frame;
	drawn_look = gfx_memory_look();
	uint64_t t0 = SDL_GetPerformanceCounter();
	second_android_end(draw_second(px, w, h, w * 4));
	part_second += SDL_GetPerformanceCounter() - t0;
	++part_seconds;
#endif
}

void platform_second_screen_held(void) {
	if (second_wanted()) platform_second_screen_draw();
}
