/* Options' Accessibility (docs/game/accessibility.md): its lines' words in
 * settings.ini and where they rest (src/core/assist.c), that its notes fit
 * their box (src/core/options_assist_text.c), and Flashes on Soft
 * (src/gfx/flash_soft.c) over pictures that flash as fast and as long as
 * they can. */
#include "test_assist.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

#include "assist.h"
#include "flash_soft.h"
#include "options_assist_text.h"

static int failures;
#define CHECK(cond, ...) do { if (!(cond)) { ++failures; printf("FAIL %s:%d: ", __FILE__, __LINE__); printf(__VA_ARGS__); printf("\n"); } } while (0)

/* Every line stands on the game as designed as it comes, and each choice
 * reads back from the word it is kept by */
static void test_lines(void) {
	for (int k = 0; k < ASSIST_COUNT; ++k) {
		Assist a = (Assist)k;
		CHECK(assist_choice(a) == 0 && assist_choices(a) >= 2, "%s: on %d of %d as it comes", assist_key(a), assist_choice(a), assist_choices(a));
		for (int c = 0; c < assist_choices(a); ++c) {
			assist_set(a, 0);
			CHECK(assist_read_line(assist_key(a), assist_word(a, c)) && assist_choice(a) == c, "%s = %s reads as choice %d, not %d", assist_key(a), assist_word(a, c), assist_choice(a), c);
		}
		CHECK(assist_read_line(assist_key(a), "a word of a later version") && assist_choice(a) == 0, "%s: a word it does not know is no choice of the player's", assist_key(a));
		assist_set(a, 99);
		CHECK(assist_choice(a) == 0, "%s: a choice past its last is taken", assist_key(a));
	}
	CHECK(!assist_read_line("fast_forward", "3x"), "another part's line of settings.ini is taken");
	CHECK(assist_percent(ASSIST_TAKEN) == 100 && assist_percent(ASSIST_DEALT) == 100 && assist_percent(ASSIST_SPEED) == 100 && !assist_helps(), "the game as designed is changed");
}

/* Where everyone plays the same, the lines that change play rest: in either
 * place, until both are left. The picture's stay, and none of them helps. */
static void test_rests(void) {
	assist_set(ASSIST_SHAKING, 1);
	assist_set(ASSIST_FLASHES, 1);
	CHECK(assist_still() && assist_soft() && !assist_helps(), "a calmer picture counts as help");
	assist_read_line("damage_taken", "50");
	CHECK(assist_percent(ASSIST_TAKEN) == 50 && assist_helps(), "half the damage is no help");
	assist_rest(ASSIST_REST_WEEK, true);
	assist_rest(ASSIST_REST_SQUARE, true);
	assist_rest(ASSIST_REST_WEEK, false);
	CHECK(assist_rests() && assist_percent(ASSIST_TAKEN) == 100 && !assist_now(ASSIST_TAKEN) && !assist_helps(), "half the damage in the Net Square");
	CHECK(assist_choice(ASSIST_TAKEN) == 2 && assist_still() && assist_soft(), "the choice is lost as it rests, or the picture's with it");
	assist_rest(ASSIST_REST_SQUARE, false);
	CHECK(!assist_rests() && assist_percent(ASSIST_TAKEN) == 50, "the choice is not back");
	for (int k = 0; k < ASSIST_COUNT; ++k) assist_set((Assist)k, 0);
}

/* The lines a note takes in the information box, wrapped by words, with
 * `letters` a line at the font's widest (8 pixels each) */
static int note_lines(const char *s, size_t letters) {
	size_t used = 0;
	int lines = 1;
	for (; *s; s += strspn(s, " ")) {
		size_t word = strcspn(s, " ");
		if (used && used + 1 + word > letters) {
			++lines;
			used = 0;
		}
		used += (used ? 1 : 0) + word;
		s += word;
	}
	return lines;
}

/* The box holds three lines and leaves a fourth off without a word: 206
 * pixels wide, or 149 beside the colours a filter moves (options_colours.h) */
static void test_notes(void) {
	for (int k = 0; k < ASSIST_COUNT; ++k)
		for (int c = 0; c < assist_choices((Assist)k); ++c) {
			const char *note = assist_note((Assist)k, c);
			CHECK(note && note_lines(note, k == ASSIST_COLOURS || k == ASSIST_STRENGTH ? 149 / 8 : 206 / 8) <= 3, "%s: a note cut off: %s", assist_key((Assist)k), note ? note : "none");
			CHECK(assist_value((Assist)k, c), "%s: choice %d has no name", assist_key((Assist)k), c);
		}
	CHECK(note_lines(assist_rest_note(), 206 / 8) <= 3, "a resting line's note is cut off: %s", assist_rest_note());
}

/* ---- flashes ---- */

enum { PIXELS = 240 * 160 };

/* A picture all of one grey (of 255) shown after those before it: its light
 * as the player sees it, 0 to 1 */
static double shown(FlashSoft *f, int grey) {
	static PictureInk px[PIXELS];
	for (int i = 0; i < PIXELS; ++i) px[i] = picture_ink(0xFF000000u | (uint32_t)grey * 0x10101u);
	double k = grey / 255.0 * (1 - flash_soft_next(f, px, PIXELS, true) / 255.0);
	return k * k;
}

/* White for `on` pictures of every `every`, black between, two seconds of
 * it: the most the light rises at once */
static double flashing(int every, int on) {
	FlashSoft f = { 0 };
	double low = 1, most = 0;
	shown(&f, 0);
	for (int i = 0; i < 120; ++i) {
		double light = shown(&f, i % every < on ? 255 : 0);
		if (light < low) low = light;
		if (light - low > most) most = light - low;
		if (i % every >= on) low = light;
	}
	return most;
}

static void test_flashes(void) {
	/* (a flash is a rise of a tenth of white's light, Xbox Accessibility Guideline 118: more than three a second are too many) */
	for (int every = 2; every < 20; ++every) {
		CHECK(flashing(every, every / 2) < 0.1, "flashes %d pictures apart rise by %.3f", every, flashing(every, every / 2));
		CHECK(flashing(every, every - 1) < 0.15, "... and by %.3f with one dark picture between", flashing(every, every - 1));
	}
	FlashSoft f = { 0 };
	CHECK(fabs(shown(&f, 140) - 140 * 140 / 65025.0) < 1e-9 && !f.dark, "the first picture is dark");
	for (int i = 0; i < 60; ++i) {
		int grey = 140 + i % 2 * 5;
		shown(&f, grey);
		CHECK(!f.dark, "a picture that hardly changes is dark by %d", f.dark);
	}
	/* a bright place after a dark one: dim at first, whole within a second and a half, never brighter than it is */
	f = (FlashSoft){ 0 };
	shown(&f, 0);
	int took = 0;
	for (double light = 0, before = 0; took < 200 && light < 0.5; ++took, before = light) {
		light = shown(&f, 181);
		CHECK(light < 0.505 && light >= before - 0.004, "a bright place comes up unevenly: %.3f after %.3f", light, before);
	}
	CHECK(took > 30 && took < 90, "a bright place took %d pictures to come up", took);
	/* the same picture again, the game paused */
	shown(&f, 0);
	shown(&f, 255);
	int dark = f.dark;
	static PictureInk white[PIXELS];
	for (int i = 0; i < PIXELS; ++i) white[i] = picture_ink(0xFFFFFFFFu);
	CHECK(dark > 150 && flash_soft_next(&f, white, PIXELS, false) == dark, "a paused picture goes on brightening");
	uint32_t px[3] = { 0x18FFFFFFu, 0x00204080u, 0xFF000000u };
	flash_soft_darken(px, 3, 0);
	CHECK(px[0] == 0x18FFFFFFu && px[1] == 0x00204080u, "no black changes a colour");
	flash_soft_darken(px, 3, 128);
	CHECK(px[0] == 0x187E7E7Eu && (px[1] & 0xFF) == 0x3F && px[2] == 0xFF000000u, "half black: %08x %08x", px[0], px[1]);
	flash_soft_darken(px, 3, 255);
	CHECK(px[0] == 0x18000000u, "all black: %08x", px[0]);
}

int test_assist(void) {
	test_lines();
	test_rests();
	test_notes();
	test_flashes();
	return failures;
}
