/* Who dives, by name: a character of the player's own (run.character,
 * src/layer/custom_hero.h) is called by his name wherever a line of ours
 * says MegaMan, in the chat box, on the PET and on the second screen. The
 * lines are written for MegaMan; what puts them in the game's codes, and
 * what draws them, asks here. */
#ifndef CW_DIVER_NAME_H
#define CW_DIVER_NAME_H

/* Every line from here on for `name`, MegaMan's own where NULL or empty */
void diver_name_set(const char *name);
/* ... his name, "MegaMan" where he dives */
const char *diver_name(void);
/* `s` with the name for MegaMan's, capitals for MEGAMAN (a Mr. Prog's): `s`
 * itself where it has neither or MegaMan dives, else kept until three more
 * lines are made. "DarkMegaMan" is another and stays; a line once made has
 * nothing left to change. */
const char *diver_words(const char *s);

#endif
