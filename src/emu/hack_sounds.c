#include "hack_sounds.h"

#include <stdio.h>

#include "bn6.h"
#include "bytes.h"
#include "emu.h"
#include "free_space.h"
#include "hook.h"
#include "rom.h"
#include "rom_hack_parts.h"
#include "song_table.h"

#define FIRST 0x3E0   /* the copies' slots: the grown table's last */
#define SAVED_LR 28   /* PlaySoundEffect's push {r1-r7, lr}: its caller's return from sp */

static const uint16_t *slots(void) {
	const RomHack *hack = rom_hack_with(HACK_MECHANICS);
	return hack ? hack->sounds : NULL;
}

uint32_t hack_sounds_of(uint32_t song, uint32_t lr) {
	const uint16_t *own = slots();
	if (!own || lr >= EMU_FREE) return song;
	for (uint32_t i = 0; own[i]; ++i)
		if (own[i] == song) return FIRST + i;
	return song;
}

static HookAct play(HookRegs *r, void *user) {
	(void)user;
	/* (PlayMusic comes through here too: its numbers are the themes') */
	if ((r->lr & ~1u) == BN6_PLAY_SOUND_BACK) r->r[0] = hack_sounds_of(r->r[0], hook_read32(r->sp + SAVED_LR));
	return HOOK_CONTINUE;
}

bool hack_sounds_install(void) {
	static bool hooked;
	const uint16_t *own = slots();
	if (!own) return true;
	for (uint32_t i = 0; own[i]; ++i) {
		const uint8_t *entry = R.data + R.layout->song_table + own[i] * BN6_SONG_ROW;
		if (!song_slot_ok((int)(FIRST + i))) {
			fprintf(stderr, "hack sounds: no slot %#x for its sound %#x\n", (unsigned)(FIRST + i), own[i]);
			return false;
		}
		song_entry_write((int)(FIRST + i), entry, entry);
	}
	if (!hooked && !(hooked = emu_hook(BN6_PLAY_SONG, play, NULL))) fprintf(stderr, "hack sounds: the hook on BN6's song start did not fit\n");
	return hooked;
}
