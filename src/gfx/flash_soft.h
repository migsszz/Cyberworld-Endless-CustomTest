/* Options' Flashes on Soft (assist.h's ASSIST_FLASHES; the measure and what
 * it holds to, docs/game/accessibility.md, Flashes): a picture suddenly much
 * brighter than the ones before is shown dark, and comes up to its own light
 * over the next. Told by the light of the whole picture, so what flickers in
 * a small part of it still does. */
#ifndef CW_FLASH_SOFT_H
#define CW_FLASH_SOFT_H

#include <stdbool.h>
#include <stdint.h>

#include "picture_ink.h"

/* A run of pictures, all 0 before its first, which is shown as it is */
typedef struct {
	bool begun;
	float used;   /* the light the eye is used to: up with the pictures' a little each, down with them at once */
	int dark;     /* how dark the last one was shown */
} FlashSoft;

/* How much black the picture `px` of `n` pixels goes under, 0 none to 255.
 * `fresh`: one the core made since the last, else the same again. */
int flash_soft_next(FlashSoft *f, const PictureInk *px, int n, bool fresh);
/* `n` pixels with their colours in the lower three bytes put under it (0:
 * left as they are) */
void flash_soft_darken(uint32_t *px, int n, int dark);

#endif
