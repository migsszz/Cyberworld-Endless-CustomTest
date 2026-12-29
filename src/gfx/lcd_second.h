/* The GBA's screen (lcd_frame.h, lcd_grid.h) on the second screen's panels,
 * where Options' 2nd screen filter is on (display_second_filter): it takes
 * what the lines above it are set to. Colour correction's colours are taken
 * where each is drawn into memory (gfx_memory_lcd): a lookup a colour, which
 * the 3DS's bottom screen can pay, where a pass over the finished picture
 * would cost it as much as the draw. LCD 3x is laid over a large display at
 * its own pixels (SecondScreen.java); the 3DS has none on either screen.
 * Frame blending stays the game's picture's: a panel stands still between
 * its draws. Options' Colour filter (colour_filter.h) is on the panels
 * whatever that line says. docs/engine/lcd.md */
#ifndef CW_LCD_SECOND_H
#define CW_LCD_SECOND_H

#include <stdbool.h>

#include "lcd_frame.h"

/* The colours the panels are drawn in now, as lcd_colours' number; and
 * whether LCD 3x lies over them */
unsigned lcd_second_colours(void);
bool lcd_second_grid(void);
/* An ARGB8888 colour as the panels show it, and `n` pixels of them in place */
uint32_t lcd_second_argb(uint32_t c);
void lcd_second_pixels(uint32_t *px, int n);

#endif
