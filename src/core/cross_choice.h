/* Which of the player's own characters are Crosses (custom_cross.h), and the
 * folder they chose for them: crosses.txt in the data folder every BN6
 * shares, a line each (settings.ini's lines are one word long, and a
 * folder's name has spaces). A character keeps its place in the list while
 * it is on, as a run holds a Cross by its place. */
#ifndef CW_CROSS_CHOICE_H
#define CW_CROSS_CHOICE_H

#include <stdbool.h>
#include <stddef.h>

#define CROSS_CHOICES 5   /* as many at once as CROSSSELECT has rows */

typedef struct {
	char dir[1024];                    /* "" none: among the ROMs alone */
	char file[CROSS_CHOICES][256];     /* their .zip's or folder's names, "" a place free */
} CrossChoice;

const CrossChoice *cross_choice(void);
/* The folder kept */
void cross_choice_folder(const char *dir);
/* `file`'s place, -1 where it is off; and it turned on in the first place free, or off: false with every place taken */
int cross_choice_at(const char *file);
bool cross_choice_turn(const char *file, bool on);

#endif
