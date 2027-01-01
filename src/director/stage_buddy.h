/* A buddy on a layer (docs/game/buddies.md): now and then a Navi waits for
 * MegaMan as he arrives, and fights beside him in the layer's battles by
 * himself (buddy_field.h). Who and where by the layer's seed alone, so a
 * checkpoint's rebuild has him again and nothing of the run keeps him. */
#ifndef CW_STAGE_BUDDY_H
#define CW_STAGE_BUDDY_H

/* As a layer begins: whether one comes along, and who; a frame of it: what
 * he says first */
void stage_buddy_begin(void);
void stage_buddy_update(void);

/* What Navi `navi` (liberation_board.h's MATE_*) says as he joins */
const char *stage_buddy_words(int navi);

#endif
