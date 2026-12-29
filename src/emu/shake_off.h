/* BN6's picture held still (assist.h's ASSIST_SHAKING): quakes and heavy
 * hits shake its camera, on its maps and in battle by one routine
 * (docs/rom/game-state.md). The engine's own shakes ask assist_still. */
#ifndef CW_SHAKE_OFF_H
#define CW_SHAKE_OFF_H

#include <stdbool.h>

/* Between frames, on the run's core alone: an online battle's own cores
 * keep the shake, since each player's memory is compared with the others'. */
void shake_off(bool off);

#endif
