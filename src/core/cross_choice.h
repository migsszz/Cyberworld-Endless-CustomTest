/* Which of the player's own characters are Crosses (custom_cross.h), which
 * dive in MegaMan's place (custom_hero.h), which a run's foes are drawn from
 * (own_foe.h), which its buddies are (stage_buddy.h), each as it is turned on, and the
 * folder they chose for them: crosses.txt in the data folder every BN6
 * shares, a line each (settings.ini's lines are one word long, and a
 * folder's name has spaces). A character keeps its place in the list while
 * it is on, as a run holds a Cross by its place. */
#ifndef CW_CROSS_CHOICE_H
#define CW_CROSS_CHOICE_H

#include <stdbool.h>
#include <stddef.h>

#define CROSS_CHOICES 5   /* as many at once as CROSSSELECT has rows */
#define CHARACTER_CHOICES 64   /* ... and as many as the setup's NAVI SELECT lists */

/* What a character of theirs can be in the game, any of them at once: one of MegaMan's Crosses, a diver in his place, a foe, a layer's buddy; an encounter (crossmod.h) the last two alone */
typedef enum { CROSS_ROLE_CROSS, CROSS_ROLE_CHARACTER, CROSS_ROLE_ENEMY, CROSS_ROLE_BUDDY, CROSS_ROLES } CrossRole;

typedef struct {
	char dir[1024];                    /* "" none: among the ROMs alone */
	char file[CROSS_CHOICES][256];     /* their .zip's or folder's names, "" a place free */
	char character[CHARACTER_CHOICES][256];   /* ... those who dive in MegaMan's place */
	char enemy[CHARACTER_CHOICES][256];       /* ... those met as foes */
	char buddy[CHARACTER_CHOICES][256];       /* ... and who may come along for a layer */
	char last[256];                    /* ... the one who dived last, "" MegaMan */
} CrossChoice;

const CrossChoice *cross_choice(void);
/* The folder kept */
void cross_choice_folder(const char *dir);
/* `file`'s place among the Crosses, -1 where it is none */
int cross_choice_at(const char *file);
/* Whether `file` is a `role`, and it made one, in the first place free, or none any more: false, as it was, with every place taken */
bool cross_choice_is(const char *file, CrossRole role);
bool cross_choice_make(const char *file, CrossRole role, bool on);
/* Who dived last kept, for the next setup to start on */
void cross_choice_dived(const char *file);

#endif
