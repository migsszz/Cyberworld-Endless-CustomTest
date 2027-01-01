#include "hack_chip_navis.h"

#include <stdio.h>

#include "bn6.h"
#include "bn6_families.h"
#include "bn6_forms.h"
#include "emu.h"
#include "hook.h"
#include "rom_hack_parts.h"

/* (r5 the object, r1 its sprite's list, an offset, r2 its number there) */
static HookAct load(HookRegs *r, void *user) {
	(void)user;
	if (r->r[1] != 4 * BN6_SPRITES_NAVIS) return HOOK_CONTINUE;
	uint32_t parent = hook_read32(r->r[5] + BN6_T1_PARENT);
	if (parent < BN6_T1_OBJECTS || parent >= BN6_T1_OBJECTS + BN6_T1_COUNT * BN6_T1_SIZE) return HOOK_CONTINUE;
	int own = rom_hack_chip_navi(hook_read8(parent + BN6_T1_TYPE), (int)r->r[2]);
	if (own < 0) return HOOK_CONTINUE;
	r->r[1] = 4 * ROM_HACK_CHIP_LIST;
	r->r[2] = (uint32_t)own;
	return HOOK_CONTINUE;
}

void hack_chip_navis_install(void) {
	if (!rom_hack_with_code()) return;
	if (!emu_hook(BN6_SPRITE_LOAD, load, NULL)) fprintf(stderr, "hack: no hook on the sprites' loading: a chip's Navi may have the boss's water or rods about him\n");
}
