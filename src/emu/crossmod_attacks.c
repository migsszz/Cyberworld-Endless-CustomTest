/* crossmod_attacks.h */
#include "crossmod_attacks.h"

#include <stdio.h>
#include <string.h>

#include "bn6.h"
#include "bn6_crossmod.h"
#include "bn6_families.h"
#include "bn6_forms.h"
#include "bn6_navis.h"
#include "bn6_panels.h"
#include "bytes.h"
#include "emu.h"
#include "rom.h"
#include "thumb_reloc.h"
#include "xattack_grow.h"

#define BUS 0x08000000u
#define MARK 0x5Au            /* a wave's third parameter where it is his, its fourth how long it poisons */
#define POISON_LEFT 6u        /* what BN6's own count of a poison panel's runs from */
#define POISON_SPEED 42u      /* frames of poison a Speed */
_Static_assert(POISON_LEFT + 5 * POISON_SPEED < 0xFF, "poison's count past its byte, 0xFF one that is never poisoned");

#define CALL 0x4B00, 0, 0     /* (ldr r3 and a BL: the next routine of its list, put_code) */
#define BX_R3 0x4718

/* `n` halfwords of code, each CALL in it turned to its routine, named after the code, by way of the code's own "bx r3" */
static void put_code(uint8_t *out, size_t room, uint32_t at, const uint16_t *code, size_t n, const uint32_t *to) {
	uint32_t veneer = 0, pool = (2 * (uint32_t)n + 3) & ~3u;
	memset(out, 0, room);
	for (size_t i = 0; i < n; ++i) {
		put16(out + 2 * i, code[i]);
		if (code[i] == BX_R3) veneer = 2 * (uint32_t)i;
	}
	for (uint32_t i = 0; i + 2 < n; ++i) {
		if (code[i] != 0x4B00 || code[i + 1] || code[i + 2]) continue;
		put16(out + 2 * i, (uint16_t)(0x4B00 | (pool - ((2 * i + 4) & ~3u)) / 4));
		thumb_bl_write(out, 2 * i + 2, at, at + veneer);
		put32(out + pool, *to++ | 1);
		pool += 4;
	}
}

void roll_code(uint8_t out[ROLL_SIZE], uint32_t at) {
	static const uint16_t code[] = {
		0xB510, 0x2000, CALL,     /* push {r4,lr}; movs r0,#0; BN6_CHIP_USE */
		0x2011, 0x2103, CALL,     /* movs r0,#17; movs r1,#3; BN6_POWER_BY_ATTACK */
		0x1C04, CALL,             /* adds r4,r0,#0; BN6_POWER_ROLLING: its numbers and, in r0, its family */
		0x813C, 0x2100, 0x80B9,   /* strh r4,[r7,#8]: the damage; movs r1,#0; strh r1,[r7,#4] */
		0xBD10, BX_R3,            /* pop {r4,pc} */
	};
	static const uint32_t to[] = { BN6_CHIP_USE, BN6_POWER_BY_ATTACK, BN6_POWER_ROLLING };
	_Static_assert(sizeof code + 2 + sizeof to <= ROLL_SIZE, "the roll's routine past its room");
	put_code(out, ROLL_SIZE, at, code, sizeof code / sizeof *code, to);
}

void wave_code(uint8_t out[WAVE_SIZE], uint32_t at) {
	static const uint16_t code[] = {
		0xB510, 0x2000, 0x2108, CALL,     /* push {r4,lr}; movs r0,#0; movs r1,#8; BN6_POWER_BY_ATTACK */
		0x8138, 0x2102, CALL,     /* strh r0,[r7,#8]: the damage; movs r1,#2; BN6_NAVI_STAT: his Speed, from 0 */
		0x3001, 0x2100 | POISON_SPEED, 0x4348, 0x3000 | POISON_LEFT,   /* adds r0,#1; movs r1,#42; muls r0,r1; adds r0,#6 */
		0x0200, 0x3000 | MARK, 0x0400, 0x3000 | BN6_WAVE_KIND,         /* lsls r0,#8; adds r0,#MARK; lsls r0,#16; adds r0,#its kind */
		0x60F8, 0x2000,           /* str r0,[r7,#0xc]: the wave's parameters; movs r0,#0 */
		0x8078, 0x80B8, 0x80F8,   /* strh r0,[r7,#2]: no element, one wave; strh r0,[r7,#4]; strh r0,[r7,#6] */
		0x201E, 0x8178,           /* movs r0,#0x1e; strh r0,[r7,#0xa]: as the wave chips' */
		0x2000 | BN6_FAMILY_WAVE, 0xBD10, BX_R3,   /* the family; pop {r4,pc} */
	};
	static const uint32_t to[] = { BN6_POWER_BY_ATTACK, BN6_NAVI_STAT };
	_Static_assert(sizeof code + 2 + sizeof to <= WAVE_SIZE, "the wave's routine past its room");
	put_code(out, WAVE_SIZE, at, code, sizeof code / sizeof *code, to);
}

/* ---- the wave ---- */

static uint32_t sprite;   /* hers, 0 not put in */

static bool is_hers(uint32_t object) {
	return hook_read8(object + BN6_T1_TYPE) == BN6_T3_WAVE && hook_read8(object + BN6_T1_PARAM + 2) == MARK;
}

uint32_t wave_sprite_of(const HookRegs *r) {
	if (!sprite || r->r[2] != 4 * BN6_SPRITES_ATTACKS || r->r[3] != 4 * BN6_WAVE_SPRITE) return 0;
	return is_hers(hook_read32(r->sp + 4)) ? sprite : 0;   /* (r5 is its sprite's part by now, itself pushed after r4) */
}

/* (r5 the wave on a panel, r0 and r1 it, r4 its kind's row, whose fourth byte is what it makes of the panel: grass on the
 * other side poison, as the mod's) */
static HookAct wave_panel(HookRegs *r, void *user) {
	(void)user;
	if (!is_hers(r->r[5]) || r->r[0] >= BN6_FIELD_COLUMNS) return HOOK_CONTINUE;
	uint32_t panel = BN6_FIELD_PANELS + BN6_PANEL_SIZE * (BN6_FIELD_COLUMNS * r->r[1] + r->r[0]);
	bool grass = hook_read8(panel + BN6_PANEL_TYPE) == BN6_PANEL_GRASS && hook_read8(panel + BN6_PANEL_ALLIANCE) != hook_read8(r->r[5] + BN6_T1_ALLIANCE);
	r->r[2] = grass ? BN6_PANEL_POISON : BN6_WAVE_NO_PANEL;
	r->r[12] = BN6_WAVE_PANEL_NEXT | 1;
	return HOOK_JUMP;
}

/* (r5 the wave, r0 what it struck, 0 nothing: whoever of the other side stands on its panel poisoned, but for one no hit takes) */
static HookAct wave_struck(HookRegs *r, void *user) {
	(void)user;
	if (!r->r[0] || !is_hers(r->r[5])) return HOOK_CONTINUE;
	uint16_t panel = hook_read16(r->r[5] + BN6_T1_PANEL_X);
	for (uint32_t o = BN6_T1_OBJECTS; o < BN6_T1_OBJECTS + BN6_T1_COUNT * BN6_T1_SIZE; o += BN6_T1_SIZE) {
		if (!(hook_read8(o + BN6_T1_IN_PLAY) & 1) || hook_read16(o + BN6_T1_PANEL_X) != panel || hook_read8(o + BN6_T1_ALLIANCE) == hook_read8(r->r[5] + BN6_T1_ALLIANCE)) continue;
		uint32_t coll = hook_read32(o + BN6_T1_COLLISION);
		if (coll && !(hook_read32(coll + BN6_COLL_FLAGS) & BN6_OBJ_INVULNERABLE)) hook_write8(coll + BN6_COLL_POISON_TIMER, hook_read8(r->r[5] + BN6_T1_PARAM + 3));
	}
	return HOOK_CONTINUE;
}

/* (each frame, r7 an object's collision data: BN6 counts a poison panel's point here from 6 down and clears it off one, so
 * a count past 6 is the wave's, a point each 7 wherever he stands, then BN6's own again. It is the battle's own byte: it
 * goes with the object, and a state keeps it) */
static HookAct poisoned(HookRegs *r, void *user) {
	(void)user;
	uint32_t at = r->r[7] + BN6_COLL_POISON_TIMER;
	uint8_t left = hook_read8(at);
	if (left <= POISON_LEFT || left == 0xFF) return HOOK_CONTINUE;
	hook_write8(at, --left);
	if ((left - POISON_LEFT) % 7 == 0) hook_write16(r->r[7] + BN6_COLL_POISON, (uint16_t)(hook_read16(r->r[7] + BN6_COLL_POISON) + 1));
	r->r[12] = BN6_PANEL_STEP_DONE | 1;
	return HOOK_JUMP;
}

/* BN6's wave, its one palette turned to poison's violet: as light where it is, white left white */
static void wave_sprite(uint32_t at, uint32_t from) {
	static uint8_t own[WAVE_SPRITE_SIZE];
	memcpy(own, R.data + from, sizeof own);
	size_t pal = 8 + (size_t)get32(own + 4 + get32(own + 4) + 4);
	for (size_t i = pal + 2; i < pal + 0x20 && i < sizeof own - 1; i += 2) {
		uint16_t c = get16(own + i);
		int v[3] = { c & 31, c >> 5 & 31, c >> 10 & 31 }, most = v[0], least = v[0];
		for (int k = 1; k < 3; ++k) {
			if (v[k] > most) most = v[k];
			if (v[k] < least) least = v[k];
		}
		put16(own + i, (uint16_t)((most * 7 + least) / 8 | least << 5 | most << 10));
	}
	emu_write(at, own, sizeof own);
}

bool wave_install(uint32_t at) {
	static const struct { uint32_t at; uint16_t code; } words[] = BN6_WAVE_CODE;
	for (size_t i = 0; i < sizeof words / sizeof *words; ++i)
		if (rom_u16(words[i].at - BUS) != words[i].code) return false;
	uint32_t from = rom_u32(rom_u32(R.layout->sprite_lists + 4 * BN6_SPRITES_ATTACKS) - BUS + 4 * BN6_WAVE_SPRITE) - BUS;
	if (from >= ROM_SIZE - WAVE_SPRITE_SIZE) return false;
	if (!emu_hook(BN6_WAVE_PANEL, wave_panel, NULL) || !emu_hook(BN6_WAVE_STRUCK, wave_struck, NULL) || !emu_hook(BN6_PANEL_STEP_TYPE, poisoned, NULL)) {
		fprintf(stderr, "crossmod: a wave's hook found no place\n");
		return false;
	}
	wave_sprite(at, from);
	sprite = at;
	return true;
}

/* A held chip's attack, a power attack of ours in the place of one that does nothing: the chip used as SlashCross's are
 * (0x08011CB4), then a sword's a LifeSword swung twice, 50 and 15 more an Attack each, another's a cannon's burst, 80 and 10 */
void chips_code(uint8_t out[CHIPS_SIZE], uint32_t at) {
	static const uint16_t code[] = {
		0xB510,                   /* 00 push {r4,lr} */
		0x2000,                   /* 02 movs r0,#0 */
		0x4B12, 0, 0,             /* 04 BN6_CHIP_USE */
		0x8AB8,                   /* 0A ldrh r0,[r7,#0x14]: the chip */
		0x4B11, 0, 0,             /* 0C BN6_CHIP_RECORD_OF */
		0x7984,                   /* 12 ldrb r4,[r0,#6]: its element */
		0x2050, 0x210A,           /* 14 movs r0,#80; movs r1,#10 */
		0x2C05, 0xD101,           /* 18 cmp r4,#5 (BN6_ELEMENT_SWORD); bne 20 */
		0x2032, 0x210F,           /* 1C movs r0,#50; movs r1,#15 */
		0x4B0D, 0, 0,             /* 20 BN6_POWER_BY_ATTACK */
		0x8138,                   /* 26 strh r0,[r7,#8]: the damage */
		0x2000, 0x80F8, 0x60F8,   /* 28 movs r0,#0; strh r0,[r7,#6]; str r0,[r7,#0xc] */
		0x7138, 0x7178,           /* 2E strb r0,[r7,#4]; strb r0,[r7,#5] */
		0x2100, 0x2200 | BN6_CANNON_BURST, 0x2332, 0x2000 | BN6_FAMILY_CANNON,   /* 32 the element, kind, mood and family, GigaCan's */
		0x2C05, 0xD103,           /* 3A cmp r4,#5; bne 46 */
		0x2180, 0x2200 | BN6_SWORD_TWICE, 0x231E, 0x2000 | BN6_FAMILY_SWORD,     /* 3E ... a sword's */
		0x70B9, 0x70FA, 0x817B,   /* 46 strb r1,[r7,#2]; strb r2,[r7,#3]; strh r3,[r7,#0xa] */
		0xBD10,                   /* 4C pop {r4,pc}: its caller's hook */
		0x4718,                   /* 4E bx r3 */
	};
	static const uint32_t calls[] = { BN6_CHIP_USE, BN6_CHIP_RECORD_OF, BN6_POWER_BY_ATTACK };
	static const uint8_t bls[] = { 0x06, 0x0E, 0x22 };
	_Static_assert(sizeof code == 0x50 && sizeof code + sizeof calls <= CHIPS_SIZE, "the chips' routine past its room");
	memset(out, 0, CHIPS_SIZE);
	for (size_t i = 0; i < sizeof code / sizeof *code; ++i) put16(out + 2 * i, code[i]);
	for (size_t i = 0; i < sizeof bls; ++i) {
		put32(out + sizeof code + 4 * i, calls[i] | 1);
		thumb_bl_write(out, bls[i], at, at + 0x4E);
	}
}

/* Its charge, as BN4's AquaSoul sets up his (0x0800CF42), the shot the chip's (kind 4, a burst one panel behind): the mod's
 * own 20 and 10 an Attack, held 65 frames, 5 fewer a Charge */
void bubble_code(uint8_t out[BUBBLE_SIZE], uint32_t at) {
	static const uint16_t code[] = {
		0xB500, 0x2101,           /* 00 push {lr}; movs r1,#1 */
		0x4B0A, 0, 0,             /* 04 BN6_NAVI_STAT: his Attack, from 0 */
		0x3001, 0x210A, 0x4348, 0x3014,   /* 0A adds r0,#1; movs r1,#10; muls r0,r1; adds r0,#20 */
		0x8138, 0x2094, 0x8178,   /* 12 strh r0,[r7,#8]; movs r0,#0x94; strh r0,[r7,#0xa] */
		0x2002, 0x70B8, 0x70F8,   /* 18 movs r0,#2; strb r0,[r7,#2]: Aqua; strb r0,[r7,#3]: its timing */
		0x2000, 0x7138, 0x7178, 0x80F8,   /* 1E movs r0,#0; strb r0,[r7,#4]; strb r0,[r7,#5]; strh r0,[r7,#6] */
		0x2004, 0x60F8,           /* 26 movs r0,#4; str r0,[r7,#0xc]: the shot */
		0x2000 | XATTACK_BN4, 0xBD00,     /* 2A the family; pop {pc} */
		0x4718,                   /* 2E bx r3 */
	};
	_Static_assert(sizeof code == 0x30 && sizeof code + 4 <= BUBBLE_SIZE, "the Bubbler's routine past its room");
	memset(out, 0, BUBBLE_SIZE);
	for (size_t i = 0; i < sizeof code / sizeof *code; ++i) put16(out + 2 * i, code[i]);
	put32(out + sizeof code, BN6_NAVI_STAT | 1);
	thumb_bl_write(out, 0x06, at, at + 0x2E);
}
