/* The Game Boy Advance's buttons as the engine reads them, a bit each. */
#ifndef CW_BUTTONS_H
#define CW_BUTTONS_H

enum {
	BTN_UP = 1 << 0,
	BTN_DOWN = 1 << 1,
	BTN_LEFT = 1 << 2,
	BTN_RIGHT = 1 << 3,
	BTN_A = 1 << 4,      /* chip / confirm */
	BTN_B = 1 << 5,      /* buster / back */
	BTN_L = 1 << 6,
	BTN_R = 1 << 7,
	BTN_START = 1 << 8,
	BTN_SELECT = 1 << 9,
	/* (the shortcuts, the engine's own, never the GBA's: fast forward,
	 * fast_forward.h, and the capsule at the picture's top,
	 * src/director/capsule.h) */
	BTN_FAST = 1 << 10,
	BTN_CAPSULE = 1 << 11,
	/* (... and those on nothing until the player gives them a button,
	 * src/director/shortcut_run.h: the folder's editor, the SubChips, the
	 * NaviCust, Options, and Battle tilt on and off) */
	BTN_FOLDER = 1 << 12,
	BTN_SUBCHIP = 1 << 13,
	BTN_NAVICUST = 1 << 14,
	BTN_OPTIONS = 1 << 15,
	BTN_TILT = 1 << 16,
};

#endif
