/* What a buddy does in battle (buddy_field.h): the keys he holds, by what stands on the field */
#ifndef CW_BUDDY_BRAIN_H
#define CW_BUDDY_BRAIN_H

#include <stdint.h>

void buddy_brain_begin(void);
/* his keys for this iteration of the battle loop, from a hook: `he` his object */
uint16_t buddy_brain(uint32_t he, uint32_t tick);

#endif
