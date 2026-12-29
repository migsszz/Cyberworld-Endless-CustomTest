/* The Accessibility page's words (assist.h): each line's name, its
 * choices, the note on each and settings.ini's own, in the plain style of
 * the game's menus (docs/voice/rules.md). They say what changes, never what
 * a player should need: no choice is named easy, and none is praised. */
#ifndef CW_OPTIONS_ASSIST_TEXT_H
#define CW_OPTIONS_ASSIST_TEXT_H

#include "assist.h"

const char *assist_name(Assist a);
const char *assist_value(Assist a, int choice);
const char *assist_note(Assist a, int choice);
/* On a line that rests where the game is now */
const char *assist_rest_note(void);
/* The information box's label on a line that changes how the game plays */
const char *assist_single_label(void);
/* What goes before the line in settings.ini */
const char *assist_setting_note(Assist a);

#endif
