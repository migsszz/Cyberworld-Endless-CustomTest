/* shake_off.h. */
#include "shake_off.h"

#include "bn6_map.h"
#include "emu.h"
#include "hook.h"

/* (r0 how far this frame's shake moves the camera, worked out from a random
 * number drawn as ever: what the next ones decide stays BN6's) */
static HookAct still(HookRegs *r, void *user) {
	(void)user;
	r->r[0] = 0;
	return HOOK_CONTINUE;
}

void shake_off(bool off) {
	static bool on;
	if (off == on) return;
	if (off) {
		if (!emu_hook(BN6_CAMERA_SHAKE_X, still, NULL)) return;
		emu_hook(BN6_CAMERA_SHAKE_Y, still, NULL);
	} else {
		emu_unhook(BN6_CAMERA_SHAKE_X);
		emu_unhook(BN6_CAMERA_SHAKE_Y);
	}
	on = off;
}
