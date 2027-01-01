/* The player's own characters a run may meet (docs/game/meta/custom-crosses.md,
 * Met in a run): those set to Character on the Mods page, kept in the run by
 * number as a layer is first made (Run.lib_custom, the Liberation mode's
 * allies' room, which no other run uses), so that a CONTINUE has the ones it
 * was saved with. */
#ifndef CW_RUN_CAST_H
#define CW_RUN_CAST_H

#include <stdbool.h>

/* Those there now into the slots free, one whose file is gone out of his: as a layer is made, but for a CONTINUE's (`again`) */
void run_cast_note(bool again);
/* The command of the one numbered `navi` (lib_custom_slot) known, before a board has him */
void run_cast_command(int navi);

#endif
