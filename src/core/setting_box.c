/* The settings' information box (setting_box.h). Drawing changes nothing. */
#include "setting_box.h"

#include "analytics_text.h"
#include "audio.h"
#include "buttons.h"
#include "controls_prompt.h"
#include "options_text.h"
#include "pet_look.h"
#include "platform.h"

#define TEXT_IN 8   /* the note's letters in from the page's left, as KeyItem's */

/* The shortcut and its tap target share the information strip. */
static SDL_Rect hint_rect(const SettingBox *b) {
	int w = control_tag_width(BTN_START, options_word(OW_DEFAULT));
	return (SDL_Rect){ b->x + b->w - w - 3, b->y - 1, w, 11 };
}

/* The white page under the label, to the right of the picture where there
 * is one (where KeyItem's tag stands) */
static SDL_Rect page_rect(const SettingBox *b) {
	int px = b->x + 2 + (b->picture ? b->picture + 3 : 0);
	return (SDL_Rect){ px, b->y + 2 + LOOK_CAPS_H + 2, b->x + b->w - 2 - px, b->h - LOOK_CAPS_H - 7 };
}

static const char *answer_word(bool yes) { return analytics_word(yes ? AW_YES : AW_NO); }

/* Yes and No on the question's last line in the page `r` */
static SDL_Rect answer_rect(SDL_Rect r, bool yes) {
	int y = r.y + r.h - LOOK_LINE - 1, x = r.x + TEXT_IN + LOOK_CHOICE_W + 2;
	if (!yes) x += look_text_width(answer_word(true)) + LOOK_CHOICE_W + 12;
	return (SDL_Rect){ x - LOOK_CHOICE_W - 3, y - 1, look_text_width(answer_word(yes)) + LOOK_CHOICE_W + 6, LOOK_LINE + 2 };
}

static bool inside(SDL_Rect r, int x, int y) { return x >= r.x && x < r.x + r.w && y >= r.y && y < r.y + r.h; }

BoxTap setting_box_tap(const SettingBox *b, int x, int y, bool asking) {
	if (!asking) return b->resets && inside(hint_rect(b), x, y) ? BOX_DEFAULT : BOX_NONE;
	SDL_Rect r = page_rect(b);
	return inside(answer_rect(r, true), x, y) ? BOX_YES : inside(answer_rect(r, false), x, y) ? BOX_NO : BOX_NONE;
}

BoxTap setting_box_answer(bool *yes) {
	uint32_t pr = P.menu_pressed;
	if (pr & BTN_B) return BOX_NO;
	if (pr & (BTN_A | BTN_START)) return *yes ? BOX_YES : BOX_NO;
	if (pr & (BTN_LEFT | BTN_RIGHT | BTN_UP | BTN_DOWN)) {
		*yes = !*yes;
		audio_sfx(SFX_CURSOR);
	}
	return BOX_NONE;
}

void setting_box_draw(const SettingBox *b) {
	SDL_Rect r = page_rect(b), reset = hint_rect(b);
	look_info(b->x, b->y, b->w, b->h, NULL);
	const char *label = b->label ? b->label : options_word(OW_INFORMATION);
	if (!b->resets || r.x + 6 + look_caps_width(label) <= reset.x) look_caps(r.x + 2, b->y + 2, label, LOOK_PAGE, (SDL_Color){ 0, 0, 0, 0 });
	fill_rect(r.x, r.y, r.w, r.h, LOOK_PAGE);
	if (b->resets) control_tag(reset.x + reset.w, b->y + 1, BTN_START, options_word(OW_DEFAULT));
}

static void words_draw(const SettingBox *b, const char *s, int less) {
	SDL_Rect r = page_rect(b);
	look_wrapped(s, r.x + TEXT_IN, r.y + 3, r.w - 2 * TEXT_IN, (r.h - 2) / LOOK_LINE - less, LOOK_INK, LOOK_INK_SHADE);
}

void setting_box_note(const SettingBox *b, const char *s) { words_draw(b, s, 0); }

void setting_box_ask(const SettingBox *b, const char *s, bool yes) {
	words_draw(b, s, 1);
	for (int k = 0; k < 2; ++k) {
		SDL_Rect a = answer_rect(page_rect(b), k == 0);
		look_text(a.x + LOOK_CHOICE_W + 3, a.y + 1, answer_word(k == 0), LOOK_INK, LOOK_INK_SHADE, TEXT_LEFT);
		if ((k == 0) == yes) look_choice(a.x, a.y);
	}
}

void setting_value_draw(int right, int y, const char *value, bool faint) {
	int l = right - look_text_width(value);
	look_text(l, y, value, faint ? LOOK_DIM : LOOK_TEXT, LOOK_SHADE, TEXT_LEFT);
	look_pointer(l - 5, y, 4, true, LOOK_ADJUST);
	look_pointer(right + 4, y, 4, false, LOOK_ADJUST);
}
