/* The GBA's screen (lcd_frame.h, lcd_grid.h) on the second screen's panels,
 * where Options' 2nd screen filter is on (display_second_filter): it takes
 * what the lines above it are set to. Colour correction's colours are taken
 * where each is drawn into memory (gfx_memory_lcd): a lookup a colour, which
 * the 3DS's bottom screen can pay, where a pass over the finished picture
 * would cost it as much as the draw. LCD 3x is laid over a large display at
 * its own pixels (SecondScreen.java); the 3DS has none on either screen.
 * Frame blending stays the game's picture's: a panel stands still between
 * its draws. docs/engine/lcd.md */
#ifndef CW_LCD_SECOND_H
#define CW_LCD_SECOND_H

#include <stdbool.h>

#include "lcd_frame.h"

/* The colour the panels are drawn in, Off with the filter or the correction
 * off, and whether LCD 3x lies over them */
LcdColour lcd_second_colour(void);
bool lcd_second_grid(void);

#endif
