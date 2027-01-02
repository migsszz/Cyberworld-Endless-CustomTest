/* A chip held as the mod of a custom Cross or character has it
 * (crossmod_chips.h): its attack used stronger, with a step up to the foe
 * or with something of his beside it, or another in its place. A power
 * attack of ours (BN6_POWER_UNUSED6) whose routine uses the chip as BN6
 * does and then asks two hooks what becomes of it
 * (docs/rom/custom-crosses.md, His chips). */
#ifndef CW_CROSSMOD_HOLD_H
#define CW_CROSSMOD_HOLD_H

#include <stdbool.h>
#include <stdint.h>

#define HOLD_SIZE 0x18u

/* Its code at `at` and its hooks: false where one finds no place */
bool hold_install(uint32_t at);
/* From a hook: whether chip `id`, its record at `record`, charges for the `k`-th */
bool hold_charges(int k, uint32_t record, uint32_t id);

#endif
