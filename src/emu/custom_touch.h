/* A finger on BN6's chip window where the second screen has it
 * (custom_below.h; docs/design/second-screen.md, The chip window below).
 * BN6's own keys, pressed for the player, take its cursor to what the
 * finger is on, and A takes it as a tap ends there: a chip, OK, the
 * emblem, a Cross. A finger held longer, or slid off, has only looked. A
 * tap on a chip picked gives it back, and those picked after it. */
#ifndef CW_CUSTOM_TOUCH_H
#define CW_CUSTOM_TOUCH_H

#include <stdbool.h>
#include <stdint.h>

/* The finger down on the window, at (x, y) of its own pixels, once a frame
 * while it is; `on` false: none, or off the window */
void custom_touch_finger(bool on, int x, int y);
/* ... let go there (told before the finger that is gone): a tap, if it
 * came down on the same place just before */
void custom_touch_tap(int x, int y);
/* This frame's keys with its own beside them; a key of the player's ends
 * what it was at */
uint32_t custom_touch_keys(uint32_t keys);

#endif
