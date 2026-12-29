/* second.h. The screen the player is on, from BN6's state once a frame
 * (docs/rom/pet-and-second-screen.md, the second screen's contexts), and the panel drawn
 * for it in the PET's frame (issue #72): the map on a layer, as Operate
 * Shooting Star keeps it up, the folder, the battle, the NaviCustomizer,
 * MegaMan's status, the Library, a mail's sender, the PET at home in the
 * town and on the PET's other screens, and the emote palette in the Net Square;
 * second_read.c reads each one's facts. */
#include "second.h"

#include <stdio.h>
#include <string.h>

#include "director.h"
#include "emu.h"
#include "guardians.h"
#include "online_visit.h"
#include "platform.h"
#include "run.h"
#include "second_battle.h"
#include "second_chips.h"
#include "second_crew.h"
#include "second_folder.h"
#include "second_frame.h"
#include "second_home.h"
#include "second_mail.h"
#include "second_navicust.h"
#include "second_palette.h"
#include "second_pet.h"
#include "second_read.h"
#include "second_shop.h"
#include "second_state.h"

SecondState S2;

/* What the second screen draws: a panel, which several screens may share */
typedef enum { PANEL_DARK, PANEL_MAP, PANEL_FOLDER, PANEL_BATTLE, PANEL_NAVICUST, PANEL_HOME, PANEL_STATUS, PANEL_LIBRARY, PANEL_MAIL, PANEL_SHOP, PANEL_TRADER,
	PANEL_PALETTE, PANEL_FORMS, PANEL_CHIPS } Panel;
static Panel panel;
static int panel_since;

/* A PET screen by the first byte of its state */
static SecondContext pet_screen(int screen) {
	switch (screen) {
	case BN6_SUBMENU_FOLDERS: return SECOND_FOLDERS;
	case BN6_SUBMENU_EDIT: return SECOND_EDIT;
	case BN6_SUBMENU_NAVICUST: return SECOND_NAVICUST;
	case BN6_SUBMENU_STATUS: return SECOND_STATUS;
	case BN6_SUBMENU_LIBRARY: return SECOND_LIBRARY;
	case BN6_SUBMENU_MAIL: return SECOND_MAIL;
	case BN6_SUBMENU_KEYITEM: return SECOND_KEYITEM;
	case BN6_SUBMENU_SUBCHIP: return SECOND_SUBCHIP;
	case BN6_SUBMENU_COMM: return SECOND_COMM;
	case BN6_SUBMENU_SAVE: return SECOND_SAVE;
	default: return SECOND_OTHER;
	}
}

static SecondContext context_now(void) {
	/* (the Net Square: its pass, the run put aside meanwhile; BN6's PET up there reads as anywhere) */
	bool away = online_visit_away();
	if (online_visit_square()) return SECOND_SQUARE;
	/* (SciLab's keynote plays over the run: the PET at home, no map of its hall) */
	if (director_keynote_on()) return SECOND_PET;
	bool home = director_in_town() || director_in_hp();
	if (!away && !director_on_layer() && !home) return SECOND_DARK;
	switch (emu_read8(emu_read32(BN6_TOOLKIT))) {
	case BN6_MODE_SUBMENU: return pet_screen(emu_read8(emu_read32(BN6_TOOLKIT + BN6_TOOLKIT_SUBMENU)));
	case BN6_MODE_SHOP: return SECOND_SHOP;
	case BN6_MODE_TRADER: return SECOND_TRADER;
	case BN6_MODE_MAIL: return SECOND_MAIL;
	case BN6_MODE_GAME: break;
	default: return SECOND_OTHER;
	}
	int sub = emu_read8(BN6_GAMESTATE);
	if (sub == BN6_SUB_PET) return second_library_up() ? SECOND_LIBRARY : second_forms_up() ? SECOND_FORMS : SECOND_PET;
	if (sub == BN6_SUB_BATTLE || sub == BN6_SUB_BATTLE_INIT) return SECOND_BATTLE;
	/* (a trader talks on the map, from BN6's trader archive: a BugFrag
	 * Trader's whole trade, a Chip Trader's before its screen) */
	if (emu_read8(BN6_CHATBOX) && emu_read32(BN6_CHATBOX_ARCHIVE) == BN6_TRADER_TEXT) return SECOND_TRADER;
	return home ? SECOND_TOWN : SECOND_NET;
}

/* The panel for a screen: its own where it has one; the PET at home on
 * its menu and its other screens and in the town; else the map */
static Panel panel_for(SecondContext c) {
	switch (c) {
	case SECOND_FOLDERS: case SECOND_EDIT: return PANEL_FOLDER;
	case SECOND_NAVICUST: return PANEL_NAVICUST;
	case SECOND_STATUS: return PANEL_STATUS;
	case SECOND_LIBRARY: return PANEL_LIBRARY;
	case SECOND_FORMS: return PANEL_FORMS;
	case SECOND_MAIL: return PANEL_MAIL;
	case SECOND_SHOP: return PANEL_SHOP;
	case SECOND_TRADER: return PANEL_TRADER;
	case SECOND_PET: case SECOND_KEYITEM: case SECOND_SUBCHIP: case SECOND_COMM: case SECOND_SAVE: return PANEL_HOME;
	case SECOND_DARK: return PANEL_DARK;
	case SECOND_BATTLE: return second_chips_up() ? PANEL_CHIPS : PANEL_BATTLE;
	case SECOND_SQUARE: return PANEL_PALETTE;
	default: break;
	}
	return S2.town ? PANEL_HOME : PANEL_MAP;
}

/* what panel `p` says, read */
static void panel_read(Panel p) {
	/* (a large display's map and battle have the request held too) */
	int w, h;
	platform_second_size(&w, &h);
	bool large = second_large(second_frame_body(w, h));
	if (p == PANEL_FOLDER) second_read_folder();
	if (p == PANEL_BATTLE || p == PANEL_CHIPS) second_read_battle(second_chips_coming());
	if (p == PANEL_NAVICUST) second_read_navicust();
	if (p == PANEL_HOME || (large && (p == PANEL_MAP || p == PANEL_BATTLE))) second_read_home();
	if (p == PANEL_STATUS || (large && p == PANEL_HOME)) second_read_status();
	if (p == PANEL_LIBRARY) second_read_library();
	if (p == PANEL_FORMS) second_read_forms();
	if (p == PANEL_MAIL) second_read_mail();
	if (p == PANEL_SHOP) second_read_shop();
	if (p == PANEL_TRADER) second_read_trader();
	if (p == PANEL_PALETTE) emote_palette_view(&S2.palette);
	if (p == PANEL_MAP) second_read_crew();
	else S2.ncrew = 0;
}

/* what the last picture showed: the panel and the state it drew from */
static Panel drawn_panel;
static SecondState drawn;

/* whether the panel would say what it said then */
static bool as_drawn(void) {
	SecondState now = S2;
	now.since = drawn.since;
	return panel == drawn_panel && !memcmp(&now, &drawn, sizeof now);
}

void second_update(void) {
	SecondContext c = context_now();
	if (c != S2.context) S2.since = 0;
	else if (S2.since < 1 << 20) ++S2.since;
	S2.context = c;
	S2.town = director_in_town() || director_in_hp();
	director_megaman_hp(&S2.hp, &S2.max_hp);
	S2.zenny = emu_read32(BN6_ZENNY);
	S2.bugfrags = emu_read32(BN6_BUGFRAGS);
	snprintf(S2.layer, sizeof S2.layer, "%s", S2.town ? "" : director_layer_label(run_reached()));
	snprintf(S2.area, sizeof S2.area, "%s", S2.town ? director_place_name() : guardian_area_in_text(run.biome, run.side_kind));
	Panel p = panel_for(c);
	panel_read(p);
	/* (the chip window comes and goes in the battle's panel: one title) */
	bool battle = (p == PANEL_BATTLE || p == PANEL_CHIPS) && (panel == PANEL_BATTLE || panel == PANEL_CHIPS);
	if (p != panel) platform_second_screen_soon();
	if (p != panel && !battle) panel_since = 0;
	else if (panel_since < 1 << 20) ++panel_since;
	panel = p;
	if (p == PANEL_FOLDER) {
		if (second_folder_touch_update(!S2.since) && !as_drawn()) platform_second_screen_soon();
	} else if (p != PANEL_PALETTE) second_chips_update();
	/* (a new panel at once, its title sliding in over two draws; the
	 * PET's home at once too as the PET's menu opens or shuts over it in
	 * the town, its banner with it) */
	if (panel_since < 2 || (p == PANEL_HOME && S2.since < 2)) platform_second_screen_soon();
}

/* The screen the player is on, in a word: a headless run's state (screen_name.c) */
const char *second_screen_word(void) {
	static const char *const word[SECOND_CONTEXTS] = { [SECOND_DARK] = "game", [SECOND_TOWN] = "town", [SECOND_NET] = "map", [SECOND_BATTLE] = "battle",
		[SECOND_PET] = "pet", [SECOND_FOLDERS] = "folders", [SECOND_EDIT] = "folder-edit", [SECOND_NAVICUST] = "navicust", [SECOND_STATUS] = "status",
		[SECOND_LIBRARY] = "library", [SECOND_MAIL] = "mail", [SECOND_KEYITEM] = "keyitem", [SECOND_SUBCHIP] = "subchip", [SECOND_COMM] = "comm",
		[SECOND_SAVE] = "save", [SECOND_SHOP] = "shop", [SECOND_TRADER] = "trader", [SECOND_OTHER] = "other", [SECOND_SQUARE] = "square", [SECOND_FORMS] = "forms" };
	return word[context_now()];
}

/* The frame's name for the panel: the PET's screen's where the PET at
 * home stands in for it */
static const char *panel_title(void) {
	static const char *const title[] = { [PANEL_MAP] = "NET", [PANEL_FOLDER] = "FOLDER", [PANEL_BATTLE] = "BATTLE", [PANEL_NAVICUST] = "NAVICUST",
		[PANEL_HOME] = "PET", [PANEL_STATUS] = "MEGAMAN", [PANEL_LIBRARY] = "LIBRARY", [PANEL_MAIL] = "E-MAIL", [PANEL_SHOP] = "SHOP", [PANEL_TRADER] = "TRADER", [PANEL_FORMS] = "FORMS" };
	switch (S2.context) {
	case SECOND_EDIT: return "FOLDER EDIT";
	case SECOND_MAIL: return "E-MAIL";
	case SECOND_KEYITEM: return "KEYITEM";
	case SECOND_SUBCHIP: return "SUBCHIP";
	case SECOND_COMM: return "COMM";
	case SECOND_SAVE: return "SAVE";
	default: return title[panel];
	}
}

/* The PET's frame, its body left for the panel; where the memory keeps
 * the last picture and the frame's facts are as they were, it stands as
 * drawn (a third of the map's draw on the 3DS's bottom screen) */
typedef struct { int w, h, slide, hp, max_hp; unsigned zenny, bugfrags; bool town, bare; const char *title; char area[32], layer[16]; } FrameFacts;
static bool framed;   /* the memory holds a frame second_draw drew (not the title's) */

void second_frame_forget(void) { framed = false; }

/* (`bare`: without its strip, the body as much taller) */
static SDL_Rect frame(int w, int h, bool bare) {
	static FrameFacts was;
	FrameFacts now;
	memset(&now, 0, sizeof now);
	now.w = w; now.h = h;
	now.slide = panel_since == 0 ? 24 : panel_since == 1 ? 8 : 0;
	now.hp = S2.hp; now.max_hp = S2.max_hp;
	now.zenny = S2.zenny; now.bugfrags = S2.bugfrags; now.town = S2.town; now.bare = bare;
	now.title = panel_title();
	memcpy(now.area, S2.area, sizeof now.area);
	memcpy(now.layer, S2.layer, sizeof now.layer);
	bool same = framed && platform_second_screen_kept() && !memcmp(&now, &was, sizeof now);
	was = now;
	framed = true;
	if (bare) return same ? second_frame_rest_body(w, h) : second_frame_run(w, h, now.title, now.slide);
	return same ? second_frame_body(w, h) : second_frame(w, h, now.title, now.slide);
}

bool second_changed(void) { return panel == PANEL_MAP || panel_since < 2 || !as_drawn(); }

uint32_t second_keys(uint32_t keys) { return second_folder_touch_keys(second_chips_keys(keys)); }

void second_describe(FILE *f) {
	if (S2.context == SECOND_EDIT) second_folder_touch_describe(f);
}

bool second_draw(int w, int h) {
	bool same = as_drawn(), stands = panel == drawn_panel && platform_second_screen_kept();
	drawn_panel = panel;
	drawn = S2;
	if (panel == PANEL_DARK) return false;
	if (panel == PANEL_CHIPS) {
		second_chips_draw(w, h, stands, same);
		second_frame_forget();   /* (its frame has no strip: the next panel's is drawn whole) */
		return true;
	}
	if (panel == PANEL_PALETTE) {
		second_palette_draw(w, h, &S2.palette);
		return true;
	}
	if (panel == PANEL_FOLDER) {
		FolderPlaces places = second_folder_places(w, h);
		frame(w, h, places.bare);
		second_folder_draw(&places);
		return true;
	}
	SDL_Rect body = frame(w, h, false);
	if (panel == PANEL_BATTLE) second_battle_draw(body);
	else if (panel == PANEL_NAVICUST) second_navicust_draw(body);
	else if (panel == PANEL_HOME) second_home_draw(body);
	else if (panel == PANEL_STATUS) second_status_draw(body);
	else if (panel == PANEL_LIBRARY) second_library_draw(body);
	else if (panel == PANEL_FORMS) second_forms_draw(body);
	else if (panel == PANEL_MAIL) second_mail_draw(body);
	else if (panel == PANEL_SHOP) second_shop_draw(body);
	else if (panel == PANEL_TRADER) second_trader_draw(body);
	else {
		/* (a dive's crew's rows over the layer's map: second_crew.h) */
		SDL_Rect map = second_map_foot(second_crew_draw(body));
		director_draw_layer_map(map.x, map.y, map.w, map.h);
	}
	return true;
}
