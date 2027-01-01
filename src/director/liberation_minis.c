/* liberation_minis.h. From the run and its layer's seed alone, as a
 * checkpoint's rebuild reads the board as the layer was made. */
#include "liberation_minis.h"

#include "devtools.h"
#include "liberation_state.h"
#include "run.h"

#define THREATS_EACH 4   /* rungs of the threat for one more */

int lib_minis_due(void) {
	/* (a `--dev dark` board is a test's, the same from build to build) */
	if (dev.minis || dev.dark) return dev.minis < LIB_MINIS ? dev.minis : LIB_MINIS;
	/* (none at the second act, where a board is first met) */
	int n = (run.depth - 1) % CYCLE_LAYERS / 3 - 1;
	n = (n < 0 ? 0 : n) + (run.depth > CYCLE_LAYERS) + run.threat / THREATS_EACH;
	return n < LIB_MINIS ? n : LIB_MINIS;
}

void lib_minis_named(int act) {
	uint8_t navi[LIB_MINIS];
	int want = 0, n = 0;
	for (int u = 1; u < LB.b.nunits; ++u) want += LB.b.unit[u].kind == UNIT_MINIBOSS;
	const int got = run_minibosses(act, run.biome, LB.darkloid, navi, want);
	for (int u = 1; u < LB.b.nunits; ++u)
		if (LB.b.unit[u].kind == UNIT_MINIBOSS && n < got) LB.navi[u] = navi[n++];
}

int lib_minis_left(void) {
	int n = 0;
	for (int u = 1; u < LB.b.nunits; ++u) n += LB.b.unit[u].kind == UNIT_MINIBOSS && !LB.b.unit[u].gone;
	return n;
}
