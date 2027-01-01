/* pet_navi.h */
#include "pet_navi.h"

#include "audio.h"
#include "bn6.h"
#include "bn6_pet.h"
#include "buttons.h"
#include "controls_prompt.h"
#include "custom_hero.h"
#include "emu.h"
#include "game.h"
#include "platform.h"
#include "run.h"
#include "title_navi.h"
#include "title_setup_text.h"

#define OPEN 4        /* STATUS up and taking keys (BN6_SUBMENU_STATE) */
#define TAG_Y 1       /* the buttons' words in its band */

static bool shown, letting_go, on_status;

/* read after the game's frame, for the draw (issue #897) */
static bool status_up(void) {
	if (emu_read8(emu_read32(BN6_TOOLKIT)) != BN6_MODE_SUBMENU) return false;
	const uint32_t m = emu_read32(BN6_TOOLKIT + BN6_TOOLKIT_SUBMENU);
	return m >= BN6_EWRAM && m < BN6_EWRAM_END && emu_read8(m) == BN6_SUBMENU_STATUS && emu_read8(m + BN6_SUBMENU_STATE) == OPEN;
}

/* his place on NAVI SELECT, -1 where his file is no longer one of the characters */
static int who(void) {
	if (!run.character || !custom_hero_worn()) return 0;
	custom_hero_look();
	const int at = custom_hero_at(run.character);
	return at < 0 ? -1 : at + 1;
}

bool pet_navi_shown(void) { return shown; }

bool pet_navi_holds(void) {
	on_status = !shown && status_up();
	if (!shown) {
		letting_go = letting_go && btn_held(BTN_A | BTN_B | BTN_START | BTN_L | BTN_R);
		return letting_go;
	}
	if (title_navi_update() == NAVI_CHOOSING) return true;
	title_navi_close();
	shown = false;
	letting_go = true;
	audio_sfx(SFX_DESC_CLOSE);
	return true;
}

uint32_t pet_navi_keys(uint32_t keys) {
	const int page = btn_pressed(BTN_L) ? NAVI_MOVES : btn_pressed(BTN_R) ? NAVI_BUILT : 0;
	if (!on_status || shown || !page) return keys;
	const int at = who();
	if (at < 0) { audio_sfx(SFX_CANCEL); return keys; }
	title_navi_open_page(at, page);
	shown = title_navi_shown();
	if (shown) audio_sfx(SFX_SELECT);
	return keys & ~(uint32_t)(KEY_L | KEY_R);
}

void pet_navi_draw(void) {
	if (shown) { title_navi_draw(P.core_x, P.core_y); return; }
	if (!on_status) return;
	control_tag(P.core_x + CORE_W - 4, P.core_y + TAG_Y, BTN_R, setup_word(SW_BUILT));
	control_tag(P.core_x + CORE_W - 74, P.core_y + TAG_Y, BTN_L, setup_word(SW_MOVES));
}

void pet_navi_shut(void) {
	if (shown) title_navi_close();
	shown = letting_go = on_status = false;
}

void pet_navi_describe(FILE *f) {
	if (shown) title_navi_describe(f);
}
