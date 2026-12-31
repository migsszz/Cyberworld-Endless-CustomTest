#include "rom_hack.h"

#include <string.h>

#ifdef CW_BN6_WIDE
static const RomHack hacks[] = {
	{ "Mega Man Battle Network 6: SF Black Ace (hack of Cybeast Gregar, USA)", "230148e1d24b64a1806b3c0ea7653ae0799280ba",
		"BR5E", 15699960, "black-ace" },
};

const RomHack *rom_hack_of(const char code[4], long size) {
	for (size_t i = 0; i < sizeof hacks / sizeof *hacks; ++i)
		if (size > 0 && (size_t)size == hacks[i].size && !memcmp(code, hacks[i].code, 4)) return &hacks[i];
	return NULL;
}
#else
const RomHack *rom_hack_of(const char code[4], long size) {
	(void)code;
	(void)size;
	return NULL;
}
#endif
