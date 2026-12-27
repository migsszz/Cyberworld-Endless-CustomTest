/* BN6's chip window on the second screen (second_chips.c), where Options'
 * Chip select puts it there (custom_below.h): its picture as BN6 draws it,
 * as large as the display takes it in whole pixels, the PET's words on
 * what its cursor is on beside it, and the finger on it (custom_touch.h). */
#ifndef CW_SECOND_CHIPS_H
#define CW_SECOND_CHIPS_H

#include <stdbool.h>
#include <stdint.h>

/* Once a frame, after the game's: the finger handed to the window (a tap
 * with none up goes nowhere), and the next draw asked for as it moves */
void second_chips_update(void);
/* Whether the window is up: its panel then, else the battle's; and whether
 * it is on its way, the Custom screen open and none of it here yet */
bool second_chips_up(void);
bool second_chips_coming(void);
/* The panel in w x h: where the memory still holds its last picture
 * (`stands`) only what is not as it was then, and with `same` no more than
 * the window's */
void second_chips_draw(int w, int h, bool stands, bool same);
/* The keys of this frame with the finger's */
uint32_t second_chips_keys(uint32_t keys);

#endif
