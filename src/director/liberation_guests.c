/* liberation_guests.h. From the run and its layer's seed alone, as a
 * checkpoint's rebuild reads the board as the layer was made. */
#include "liberation_guests.h"

#include "devtools.h"
#include "lib_mode.h"
#include "liberation_team.h"
#include "run.h"

#define THREATS_EACH 4   /* rungs of the threat for one more */

/* (a `--dev dark` board is a test's, the same from build to build) */
static bool come(void) { return !run_liberation() && (!dev.dark || dev.guests); }

int lib_guest_room(int own) {
	if (!come()) return own;
	int room = own + (run.depth > CYCLE_LAYERS) + run.threat / THREATS_EACH;
	return room < LIB_TEAM - 1 ? room : LIB_TEAM - 1;
}

static bool held(const LibTeam *t, int navi) {
	for (int i = 0; i < t->nheld; ++i) if (t->held[i] == navi) return true;
	return false;
}

int lib_guests(const LibTeam *t, uint8_t navi[LIB_HELD]) {
	int n = 0;
	if (!come()) return 0;
	for (int k = 0; k < LIB_EVERY && n < LIB_HELD; ++k) {
		const int a = lib_ally_navi(k);
		/* (the player's own: the run's, run_cast.h) */
		if (lib_custom_slot(a) >= 0 && (!lib_custom_id(a) || lib_custom_id(a) == run.character)) continue;
		if (!held(t, a) && lib_navi_there(a)) navi[n++] = (uint8_t)a;
	}
	uint32_t r = run.layer_seed ^ 0x6E57u;
	for (int i = n - 1; i > 0; --i) {
		r = r * 1103515245u + 12345u;
		const int j = (int)(r >> 16) % (i + 1);
		const uint8_t was = navi[i];
		navi[i] = navi[j];
		navi[j] = was;
	}
	return n;
}
