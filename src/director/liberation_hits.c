/* What a command does something to on a liberation's board, from where the
 * Navi in play stands and faces (liberation_state.h): shown as its window is
 * open (liberation_draw.c). Reads only. */
#include <stdlib.h>

#include "liberation_state.h"
#include "liberation_team.h"
#include "liberation_words.h"

static const int dirs[4][2] = { { 1, 0 }, { 0, 1 }, { -1, 0 }, { 0, -1 } };

/* The unit a SneakAttack from the Navi in play reaches: one or two ahead,
 * a guardian not struck already, -1 none */
int lib_sneak_target(int fx, int fy) {
	for (int d = 0; d < 2 && fx >= 0; ++d) {
		int u = lib_unit_at(fx + d * dirs[LB.face][0], fy + d * dirs[LB.face][1]);
		if (u > 0 && !lib_unit_navi(u) && !LB.weak[u]) return u;
	}
	return -1;
}

/* a panel a command's battle frees beside the one fought for */
bool lib_freed_with(int x, int y) {
	return lib_liberable(&LB.b, x, y) && lib_unit_at(x, y) < 0 && LB.b.kind[y][x] != LIB_HOLE;
}

static int hit(int n, int x, int y, int xs[LIB_HITS], int ys[LIB_HITS]) {
	xs[n] = x; ys[n] = y;
	return n + 1;
}

/* The team LifeMelody is sung for from the panel of the Navi in play, or the whole of it, himself too, under MagnetBarrier */
static int mates_hit(bool all, int xs[LIB_HITS], int ys[LIB_HITS]) {
	int n = 0;
	for (int k = 0; k < LB.b.team.n; ++k) {
		bool me = k == LB.in_play;
		int x = me ? LB.mx : LB.b.mate[k].x, y = me ? LB.my : LB.b.mate[k].y;
		if (!LB.b.mate[k].out && (all || (!me && !LB.mate[k].acted && abs(x - LB.mx) + abs(y - LB.my) <= 1))) n = hit(n, x, y, xs, ys);
	}
	return n;
}

/* The panels of a command's shape its battle frees, or NumberCheck's items and traps */
static int shape_hit(int command, int fx, int fy, int xs[LIB_HITS], int ys[LIB_HITS]) {
	bool bomb = command == LIB_DO_BOMB;
	int sx[6], sy[6], of = lib_command_panels(&LB.b, command, bomb ? LB.mx : fx, bomb ? LB.my : fy, LB.face, sx, sy), n = 0;
	for (int i = 0; i < of; ++i) {
		int kind = LB.b.kind[sy[i]][sx[i]];
		if (command == LIB_DO_NUMBER ? kind == LIB_ITEM || kind == LIB_TRAP : lib_freed_with(sx[i], sy[i])) n = hit(n, sx[i], sy[i], xs, ys);
	}
	return n;
}

int lib_menu_hits(int xs[LIB_HITS], int ys[LIB_HITS]) {
	int fx, fy, command = lib_mate_command(LB.in_play);
	if (LB.step != LIB_STEP_MENU || !LB.can[LB.menu] || LB.menu == LIB_CMD_PASS) return 0;
	lib_faced(&fx, &fy);
	if (LB.menu == LIB_CMD_LIBERATE) {
		if (fx < 0 || lib_unit_at(fx, fy) >= 0) return 0;
		/* (sung for by LifeMelody: five ahead) */
		return LB.mate[LB.in_play].melody && lib_freed_with(fx, fy) ? shape_hit(LIB_DO_MELODY, fx, fy, xs, ys) : hit(0, fx, fy, xs, ys);
	}
	if (command == LIB_DO_MAGNET || command == LIB_DO_MELODY) return mates_hit(command == LIB_DO_MAGNET, xs, ys);
	if (command != LIB_DO_SNEAK) return shape_hit(command, fx, fy, xs, ys);
	int u = lib_sneak_target(fx, fy);
	return u > 0 ? hit(0, LB.b.unit[u].x, LB.b.unit[u].y, xs, ys) : 0;
}
