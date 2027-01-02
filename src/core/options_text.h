/* Options' words (options_text.c), and those of the Shortcuts screen over
 * it (shortcuts.h): its pages, its lines, their notes,
 * the Display and Audio pages' choices, START's hint and question, settings.ini's notes for the display's
 * lines, the sound, mGBA's filter's level, the output, the music, the
 * effects, fast forward and the
 * controller's vibration and trigger effects,
 * in the plain style of the game's menus (docs/voice/rules.md), apart from the
 * logic that says when. */
#ifndef CW_OPTIONS_TEXT_H
#define CW_OPTIONS_TEXT_H

#include <stdbool.h>
#include <stddef.h>

typedef enum {
	OW_TITLE,           /* the head's name */
	OW_CONTROLS, OW_CONTROLS_NOTE,   /* the Game page's lines */
	OW_AUDIO,           /* the pages' names: Display, Audio, Game */
	OW_SOUND,           /* the Audio page's line */
	OW_GBA, OW_GBA_NOTE,
	OW_SOFT, OW_SOFT_NOTE,
	OW_DISPLAY, OW_GAME,
	OW_FULLSCREEN, OW_FULLSCREEN_ON_NOTE, OW_FULLSCREEN_OFF_NOTE,   /* the Display page's lines */
	OW_SCALE,
	OW_AUTO, OW_WHOLE, OW_FILL, OW_STRETCH,   /* (in DisplayScale's order) */
	OW_AUTO_NOTE, OW_WHOLE_NOTE, OW_FILL_NOTE, OW_STRETCH_NOTE,
	OW_SMOOTH, OW_SMOOTH_ON_NOTE, OW_SMOOTH_OFF_NOTE,
	OW_ON, OW_OFF,
	OW_INFORMATION,     /* the information box's label, KeyItem's */
	OW_MUSIC, OW_MUSIC_ON_NOTE, OW_MUSIC_OFF_NOTE,   /* the Audio page's lines (sound_heard.h) */
	OW_EFFECTS, OW_EFFECTS_ON_NOTE, OW_EFFECTS_OFF_NOTE,
	OW_FAST, OW_FAST_ON_NOTE, OW_FAST_OFF_NOTE,   /* the Game page's fast forward line (fast_forward.h) */
	OW_VIBRATION, OW_WEAK, OW_MEDIUM, OW_STRONG,   /* the Audio page's controller lines (feel_out.h; FEEL_WEAK's order) */
	OW_VIBRATION_ON_NOTE, OW_VIBRATION_OFF_NOTE,
	OW_TRIGGERS, OW_TRIGGERS_ON_NOTE, OW_TRIGGERS_OFF_NOTE,
	OW_COLOUR, OW_COLOUR_GBA_NOTE, OW_COLOUR_OFF_NOTE,   /* the Display page's GBA screen (display.h); its GBA is OW_GBA */
	OW_VBA, OW_NDS, OW_PSP, OW_COLOUR_VBA_NOTE, OW_COLOUR_NDS_NOTE, OW_COLOUR_PSP_NOTE,   /* (the shaders', LcdColour's order) */
	OW_BLEND, OW_SIMPLE, OW_SMART, OW_LCD, OW_LCD_FAST,   /* (LcdBlend's order from Simple; Off OW_OFF) */
	OW_BLEND_OFF_NOTE, OW_SIMPLE_NOTE, OW_SMART_NOTE, OW_LCD_NOTE, OW_LCD_FAST_NOTE,   /* (LcdBlend's order) */
	OW_LCD3X, OW_LCD3X_ON_NOTE, OW_LCD3X_OFF_NOTE,
	OW_FILTER, OW_FILTER_ON_NOTE, OW_FILTER_COLOUR_NOTE, OW_FILTER_OFF_NOTE,   /* those lines on the second screen too (lcd_second.h); the 3DS's Colour correction alone */
	OW_VOXEL, OW_VOXEL_ON_NOTE, OW_VOXEL_OFF_NOTE,
	OW_STEREO, OW_STEREO_ON_NOTE, OW_STEREO_OFF_NOTE,   /* the same line on the 3DS: its 3D screen */
	OW_DEFAULT,         /* START's hint on the band: the page's lines back */
	OW_ASK_DISPLAY, OW_ASK_AUDIO, OW_ASK_GAME,   /* ... its question, a page each (PAGE_*'s order) */
	OW_MGBA, OW_MGBA_NOTE,   /* the Sound line's third (SoundFilter's order after OW_SOFT) */
	OW_OUTPUT, OW_SPEAKERS, OW_HEADPHONES, OW_MONO,   /* the Audio section's Output (sound_filter.h; SoundOutput's order) */
	OW_SPEAKERS_NOTE, OW_HEADPHONES_NOTE, OW_MONO_NOTE,
	OW_MUSIC_LOW_NOTE, OW_EFFECTS_LOW_NOTE,   /* Music's and Effects' notes under the game's own level */
	OW_TOUCH, OW_TOUCH_AUTO_NOTE, OW_TOUCH_OFF_NOTE,   /* the Game page's touch controls line (touch.h) */
	OW_TO_TITLE, OW_TO_TITLE_NOTE, OW_ASK_TITLE,   /* ... its Return to title in a run, and its question */
	OW_DISCORD, OW_DISCORD_ON_NOTE, OW_DISCORD_OFF_NOTE,   /* ... its Discord line, the desktops' (discord.h) */
	OW_RUN, OW_HOLD_B, OW_ALWAYS, OW_RUN_HOLD_NOTE, OW_RUN_ALWAYS_NOTE,   /* ... its Run line (field_buttons.h) */
	OW_REACH, OW_BN6, OW_WIDE, OW_REACH_BN6_NOTE, OW_REACH_WIDE_NOTE,   /* ... its A's reach line (field_buttons.h) */
	OW_OP_HUD, OW_DETAILED, OW_OP_HUD_DETAILED_NOTE, OW_OP_HUD_SIMPLE_NOTE,   /* ... its Real-Op HUD line (field_buttons.h) */
	OW_SAVES, OW_SAVES_NOTE, OW_ROMS, OW_ROMS_NOTE,   /* ... its Saves and ROMs lines on the title */
	OW_BN5_MUSIC, OW_BN5_DS_NOTE, OW_BN5_GBA_NOTE,   /* the Audio page's BN5 music (bn5_gba.h): OW_NDS or OW_GBA */
	OW_TILT, OW_TILT_NOTE,
	OW_CHIPS, OW_MAIN, OW_SECOND, OW_CHIPS_MAIN_NOTE, OW_CHIPS_SECOND_NOTE,   /* the Display page's Chip select, with a second screen */
	OW_JACK, OW_ENDLESS, OW_BN5, OW_BN4,
	OW_ENDLESS_NOTE, OW_BN6_NOTE, OW_BN5_NOTE, OW_BN4_NOTE,
	OW_SHORTCUTS, OW_SHORTCUTS_NOTE,   /* the Game page's Shortcuts, a screen of its own (shortcuts.h) */
	OW_NONE, OW_CAPSULE, OW_FOLDER, OW_SUBCHIP, OW_NAVICUST,   /* ... what a button does there, beside OW_FAST, OW_TITLE and OW_TILT */
	OW_NONE_DOES, OW_FAST_DOES, OW_CAPSULE_DOES, OW_FOLDER_DOES, OW_SUBCHIP_DOES, OW_NAVICUST_DOES, OW_OPTIONS_DOES, OW_TILT_DOES,
	OW_NO_SPARE, OW_NO_PAD, OW_FIND_BUTTON, OW_FIND_KEY,   /* ... no button left over; right of its tabs */
	OW_ASK_SHORTCUTS,   /* ... START's question, for the tab shown */
	OW_ACCESS, OW_ACCESSIBILITY, OW_ASK_ACCESS,   /* the Accessibility page (options_assist_text.h): its tab, its band, START's question */
	OW_ADDONS, OW_ADDONS_NOTE,   /* the title's Add-ons line under ROMs, a page of its own (options_addons.c) */
	OW_MODS, OW_MODS_NOTE,   /* ... and the Mods line under it, the player's own characters (options_cross.c) */
	OW_ADDON, OW_SPRITES, OW_SOUNDS, OW_UI, OW_ENEMIES, OW_ADDON_CHIPS, OW_CROSSES,   /* ... its lines, with OW_MUSIC before OW_UI */
	OW_ADDON_ON_NOTE, OW_ADDON_OFF_NOTE, OW_SPRITES_ON_NOTE, OW_SPRITES_OFF_NOTE, OW_SOUNDS_ON_NOTE, OW_SOUNDS_OFF_NOTE,   /* ... each on, then off, in the lines' order */
	OW_SONGS_ON_NOTE, OW_SONGS_OFF_NOTE, OW_UI_ON_NOTE, OW_UI_OFF_NOTE, OW_ENEMIES_ON_NOTE, OW_ENEMIES_OFF_NOTE,
	OW_ADDON_CHIPS_ON_NOTE, OW_ADDON_CHIPS_OFF_NOTE, OW_CROSSES_ON_NOTE, OW_CROSSES_OFF_NOTE,
	OW_ADDON_NONE, OW_ADDON_UNIFIED, OW_ADDON_WHICH_NOTE, OW_ADDON_ALONE_NOTE, OW_ADDON_UNIFIED_NOTE,   /* ... with several there, the names of none and of both as one, and what each choice is */
	OW_ADDON_MISSING_NOTE, OW_ADDON_PUT_NOTE, OW_ADDON_WHOLE_NOTE,   /* ... no hack in the folder (added on the ROMs page, or by hand), or no cartridge beside it */
	OW_PATCHES, OW_PATCHES_FOUND, OW_PATCHES_MISSING, OW_PATCHES_PICK, OW_PATCHES_PUT,   /* ... Patches: its value, what was found, what A does (or where to put them) */
	OW_PATCHES_OPEN, OW_PATCHES_SAME, OW_PATCHES_LOST,   /* ... its chooser open, nothing new in the folder, one not kept */
	OW_SPRITES_ALL_NOTE, OW_SPRITES_NONE_NOTE,   /* ... Sprites on, or off, with Enemies, Chips and Crosses the same */
	OW_NEXT_START, OW_ASK_ADDONS,   /* ... its box's label on a line that plays from the next start on, START's question */
	OW_CROSS_FILES, OW_ROLE_CROSS, OW_ROLE_CHARACTER, OW_ROLE_ENEMY, OW_ROLE_BUDDY, OW_ROLE_PLAY, OW_TAB_CHARACTERS, OW_TAB_ENCOUNTERS,   /* ... and the Mods page's: their folder, what one can be (Character short beside another), and a character's line */
	OW_MOD_NOTE, OW_CHARACTER_OFF_NOTE, OW_ENEMY_ON_NOTE, OW_ENEMY_OFF_NOTE, OW_ENCOUNTER_NOTE, OW_BUDDY_ON_NOTE, OW_BUDDY_OFF_NOTE,
	OW_CROSS_ON_NOTE, OW_CHARACTER_NOTE, OW_CROSS_OFF_NOTE, OW_CROSS_FULL_NOTE, OW_CROSS_GONE_NOTE, OW_CROSS_FAILED_NOTE, OW_CHARACTER_FAILED_NOTE,
	OW_CROSS_PICK, OW_CROSS_PUT, OW_CROSS_OPEN, OW_CROSS_ADDED, OW_CROSS_LOST,   /* ... that folder: what A does (or where to put them), its chooser open, and what it came to */
	OW_COUNT
} OptionsWord;
const char *options_word(OptionsWord w);
/* Return to title's question with where the run goes on from (`where`,
 * the quit prompt's line; NULL: none to say), into `out` */
void options_title_ask(char *out, size_t n, const char *where);
/* Music's and Effects' value at `level` (sound_heard.h): its number, or Off */
const char *options_level_word(int level);

/* settings.ini's lines before the sound line: what it is */
const char *options_sound_note(void);
/* ... before mGBA's filter's level and the output's */
const char *options_low_pass_note(void);
const char *options_output_note(void);
/* ... before the music's and the effects' */
const char *options_music_note(void);
const char *options_effects_note(void);
/* ... before an add-on's parts */
const char *options_addon_note(void);
/* ... before BN5's music's */
const char *options_bn5_music_note(void);
/* ... before the display's: screen, smooth_motion, fullscreen and the
 * GBA's screen's colour_correction, interframe_blending, lcd3x and
 * second_screen_filter */
const char *options_screen_note(void);
const char *options_smooth_note(void);
const char *options_fullscreen_note(void);
const char *options_colour_note(void);
const char *options_blend_note(void);
const char *options_lcd3x_note(void);
const char *options_filter_note(void);
const char *options_voxel_note(void);
const char *options_jack_note(void);
const char *options_tilt_note(void);
const char *options_chips_note(void);
/* ... before fast forward's */
const char *options_fast_note(void);
const char *options_fast_music_note(void);
/* ... before the run's */
const char *options_run_note(void);
/* ... before A's reach */
const char *options_reach_note(void);
/* ... before Real-Op HUD */
const char *options_realop_hud_note(void);
/* ... before the controller's vibration and trigger effects */
const char *options_vibration_note(void);
const char *options_triggers_note(void);
/* ... before the touch controls' */
const char *options_touch_note(void);

#endif
