/* navi_played.h */
#include "navi_played.h"

#include <stdio.h>

#include "bn6.h"
#include "bn6_forms.h"
#include "bn6_link.h"
#include "emu.h"
#include "hook.h"
#include "navi_powers5.h"
#include "rom.h"

static volatile int who;

static int of(int navi, uint32_t at) { return R.data[BN6_PLAYED_NAVIS + BN6_PLAYED_NAVI_SIZE * (uint32_t)navi + at - 0x08000000u]; }

NaviPlayedMoves navi_played_moves(int navi) {
	if (navi <= 0 || navi > NAVI_PLAYED_LAST || !R.data) return (NaviPlayedMoves){ 0xFF, 0xFF, 0xFF };
	return (NaviPlayedMoves){ of(navi, BN6_PLAYED_CHARGED), of(navi, BN6_PLAYED_LEFT), of(navi, BN6_PLAYED_CHIPS) };
}

/* (r5 a player about to be made who its side's NaviStats say) */
static HookAct made(HookRegs *r, void *user) {
	(void)user;
	const uint32_t settings = hook_read32(BN6_BATTLE_SETTINGS);
	if (hook_read8(r->r[5] + BN6_T1_ALLIANCE) || !settings || hook_read8(settings + BN6_SETTINGS_MODE) == BN6_BATTLE_LINK) return HOOK_CONTINUE;
	if (!who) { navi_powers5_made(); return HOOK_CONTINUE; }
	const NaviPlayedMoves m = navi_played_moves(who);
	hook_write8(BN6_BATTLE_NAVI + BN6_NS_NAVI, (uint8_t)who);
	hook_write8(BN6_BATTLE_NAVI + BN6_NS_CHARGED, (uint8_t)m.charged);
	if (m.chips != 0xFF) hook_write8(BN6_BATTLE_NAVI + BN6_NS_CHIPS, (uint8_t)m.chips);
	/* (a program's on B and back stays) */
	if (m.left != 0xFF && hook_read8(BN6_BATTLE_NAVI + BN6_NS_LEFT) == 0xFF) hook_write8(BN6_BATTLE_NAVI + BN6_NS_LEFT, (uint8_t)m.left);
	return HOOK_CONTINUE;
}

bool navi_played_hooked(void) {
	static int done;   /* (0 not tried, 1 in, -1 refused) */
	if (!done) done = emu_hook(BN6_PLAYER_WHO, made, NULL) ? 1 : -1;
	return done > 0;
}

bool navi_played(int navi) {
	who = navi > 0 && navi <= NAVI_PLAYED_LAST && navi_played_hooked() ? navi : 0;
	return who == navi;
}
