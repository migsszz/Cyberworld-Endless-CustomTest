/* A hack's own sounds kept beside ours (docs/rom/rom-hacks.md, Its chips and
 * sounds). A hack fills song slots the cartridge leaves empty, which the
 * engine gives to BN5's and BN4's sounds. Its entries are copied to slots of
 * the grown song table, and PlaySoundEffect called from the hack's own code
 * goes on with the copy's number. A call from the engine's room, past the
 * game's, keeps its own. */
#ifndef CW_HACK_SOUNDS_H
#define CW_HACK_SOUNDS_H

#include <stdbool.h>
#include <stdint.h>

/* Once a core, after the song table has grown; nothing without a hack.
 * False, said, where the copies or the hook did not fit */
bool hack_sounds_install(void);
/* Song `song` as PlaySoundEffect plays it for a caller returning to `lr` */
uint32_t hack_sounds_of(uint32_t song, uint32_t lr);

#endif
