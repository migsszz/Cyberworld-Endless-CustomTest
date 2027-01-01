/* Which of the player's own characters are Crosses (custom_cross.h) and
 * which dive in MegaMan's place (custom_hero.h), and the
 * folder they chose for them: crosses.txt in the data folder every BN6
 * shares, a line each (settings.ini's lines are one word long, and a
 * folder's name has spaces). A character keeps its place in the list while
 * it is on, as a run holds a Cross by its place. */
#ifndef CW_CROSS_CHOICE_H
#define CW_CROSS_CHOICE_H

#include <stdbool.h>
#include <stddef.h>

#define CROSS_CHOICES 5   /* as many at once as CROSSSELECT has rows */
#define CHARACTER_CHOICES 16   /* ... and as many as the setup's Navi row turns through */

/* What a character of theirs is in the game: nothing, one of MegaMan's Crosses, or a diver in his place */
typedef enum { CROSS_ROLE_OFF, CROSS_ROLE_CROSS, CROSS_ROLE_CHARACTER, CROSS_ROLES } CrossRole;

typedef struct {
	char dir[1024];                    /* "" none: among the ROMs alone */
	char file[CROSS_CHOICES][256];     /* their .zip's or folder's names, "" a place free */
	char character[CHARACTER_CHOICES][256];   /* ... those who dive in MegaMan's place */
	char last[256];                    /* ... the one who dived last, "" MegaMan */
} CrossChoice;

const CrossChoice *cross_choice(void);
/* The folder kept */
void cross_choice_folder(const char *dir);
/* `file`'s place among the Crosses, -1 where it is none */
int cross_choice_at(const char *file);
/* What `file` is, and it made so, in the first place free: false, as it was, with every place taken */
CrossRole cross_choice_role(const char *file);
bool cross_choice_make(const char *file, CrossRole role);
/* Who dived last kept, for the next setup to start on */
void cross_choice_dived(const char *file);

#endif
