/* BN6's Custom screen as the second screen shows and drives it
 * (docs/rom/battle.md, The Custom screen's window): its window as the
 * picture has it (custom_below.c), its cursor's way from one element to
 * the next and where each stands in the window (custom_touch.c). Its
 * state's bytes are bn6.h's and bn6_forms.h's. */
#ifndef CW_BN6_CUSTOM_H
#define CW_BN6_CUSTOM_H

#include "bn6.h"
#include "bn6_forms.h"

/* The window is BG3's while the battle is on its Custom screen: one map of 32 x 32 cells, */
#define BN6_WINDOW_MAP_COLS   32          /* ... cells across, */
#define BN6_WINDOW_MAP_ROWS   32          /* ... and down, 2 bytes each */
#define BN6_WINDOW_COLS       15          /* ... the window in its columns 0-14 (blank with none up; as it slides, only what shows is written), */
#define BN6_WINDOW_EDGE_ROW   10          /* ... whose last column is never blank on this row while any of it shows, */
#define BN6_WINDOW_HP_COLS    6           /* ... MegaMan's HP in 15-20, right of it, the foes' names in 22-30 */
#define BN6_WINDOW_STEP       12          /* the pixels a frame it slides by: BG3's scroll from 108 to 0 opening, 12 to 120 as SELECT hides it */
#define BN6_MODE_SLIDING      0x00        /* BN6_CUSTOM_MODE: sliding in as a turn begins, ten frames, the first two with none of it in the picture */
/* The sprites on the window (the cursor, the picks, the emblem, a Cross's row) are its objects of priority 1; the field's
 * have others. MegaMan's mood under his HP is two objects of these tiles in this palette (0x0801CDEC), which slide with it */
#define BN6_WINDOW_PRIORITY   1
#define BN6_MOOD_TILE_LEFT    0x3B4
#define BN6_MOOD_TILE_RIGHT   0x3BC
#define BN6_MOOD_PALETTE      0xC

/* Its keys while it shows the chips (mode BN6_MODE_CHIPS): 0x08028B74, called from 0x08026CCC. LEFT, RIGHT, UP and DOWN go to the
 * element the one under the cursor names, from the repeat's halfword; A runs its type's own (the table at 0x08028C9C); START goes to
 * OK; B (0x08029032) takes the last pick back, the capsule on it with it (BN6_CAPSULE_UNDO), ColonelSoul's chip out of his button in its
 * turn, or with none a Cross chosen on this screen; SELECT hides the window */
#define BN6_ELEMENTS          12          /* BN6_CUSTOM_ELEMENTS: 0-9 the hand, BN6_CUSTOM_OK, BN6_CUSTOM_EMBLEM */
#define BN6_ELEMENT_DOWN      0x01        /* u8 the element DOWN goes to, UP too: but from the top row and OK UP opens CROSSSELECT where it may */
#define BN6_ELEMENT_LEFT      0x02        /* u8 ... LEFT, */
#define BN6_ELEMENT_RIGHT     0x03        /* u8 ... and RIGHT */
#define BN6_ELEMENT_NOWHERE   0xFF        /* ... none that way */
#define BN6_CUSTOM_PICKS_MOST 5           /* the chips a turn takes (0x08028CD6) */
/* What may stand in the hand's last two places, elements 8 and 9, by their types (BN6_ELEMENT_TYPE; none of these a chip's, OK's or
 * the emblem's): the cursor frames SHUFFLE and the button as one (0x08028938), a capsule as a chip (0x08028894) */
#define BN6_TYPE_SHUFFLE      4           /* SHUFFLE, ChpShufl's and SearchSoul's: its left place, */
#define BN6_TYPE_SHUFFLE_END  5           /* ... and its right */
#define BN6_TYPE_CAPSULE      6           /* MeddySoul's two capsules (bn5_capsules.h) */
#define BN6_TYPE_CAPSULE_2    7
#define BN6_TYPE_BUTTON       8           /* DustCross's Trash Chute, ColonelSoul's button: left, */
#define BN6_TYPE_BUTTON_END   9           /* ... and right */
#define BN6_BUTTON_AT         8           /* the first of the two */
#define BN6_BUTTON_LEFT       0x04        /* u8 SHUFFLE's and the Trash Chute's first element's: the times left to take it this turn */
#define BN6_BUTTON_PICK       0x05        /* u8 ColonelSoul's first element's: how many picks were before the chip in it, */
#define BN6_BUTTON_CHIP       0x08        /* u32 ... that chip, */
#define BN6_BUTTON_TAKEN      2           /* ... once its BN6_ELEMENT_STATE is this (soulcolonel.c) */

/* Where they stand in the window, in its pixels (the cursor's places, by an element's type: the table at 0x0802886C) */
#define BN6_WINDOW_SLOT_X     8           /* the hand's five columns, */
#define BN6_WINDOW_SLOT_W     16
#define BN6_WINDOW_SLOT_Y     104         /* ... its two rows, a chip's icon over its code */
#define BN6_WINDOW_SLOT_H     24
#define BN6_WINDOW_OK_X       88          /* OK, the emblem under it, */
#define BN6_WINDOW_OK_Y       110
#define BN6_WINDOW_EMBLEM_Y   134
#define BN6_WINDOW_PICKS_Y    26          /* ... and the picks over them, one under another from the first */
#define BN6_WINDOW_PICK_H     16
#define BN6_WINDOW_TAB_Y      86          /* the tab under the chip's picture that names CROSSSELECT (UP), on which it has "B:EXIT", */
#define BN6_WINDOW_CROSS_Y    8           /* ... and its rows over it */
#define BN6_WINDOW_CROSS_H    16
#define BN6_WINDOW_CARD_W     84          /* the picture's and CROSSSELECT's side of the window */

#endif
