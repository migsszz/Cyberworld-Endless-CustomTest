/* KeyItem's information box at the foot of a settings screen, Options'
 * and the Shortcuts one (shortcuts.h): the note on the line under the
 * cursor, START's DEFAULT in its strip, and START's question in the note's
 * place with BN6's Yes and No; and a line's value between the PET's small
 * arrows. */
#ifndef CW_SETTING_BOX_H
#define CW_SETTING_BOX_H

#include <SDL.h>
#include <stdbool.h>

/* Where it stands, and how much of its left a picture takes (Options'
 * scene; 0 none). `resets`: START puts the page's lines back. `label`: its
 * strip's, KeyItem's INFORMATION where NULL */
typedef struct { int x, y, w, h, picture; bool resets; const char *label; } SettingBox;

/* The box with its label, START's hint and its empty page */
void setting_box_draw(const SettingBox *b);
/* The note on it, or the question, the green triangle at Yes or No */
void setting_box_note(const SettingBox *b, const char *s);
void setting_box_ask(const SettingBox *b, const char *s, bool yes);

/* Where a tap lands: START's hint, or an answer while it asks */
typedef enum { BOX_NONE, BOX_DEFAULT, BOX_YES, BOX_NO } BoxTap;
BoxTap setting_box_tap(const SettingBox *b, int x, int y, bool asking);
/* The question's frame: the pad turns between the two, A or START gives
 * the one under the cursor, B is No; BOX_NONE until one is given */
BoxTap setting_box_answer(bool *yes);

/* A line's value, its right edge at `right`, an arrow either side: Left
 * and Right turn it; `faint` for none */
void setting_value_draw(int right, int y, const char *value, bool faint);

#endif
