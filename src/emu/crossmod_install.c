/* crossmod_install.h */
#include "crossmod_install.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "bn6.h"
#include "bn6_attacks.h"
#include "bn6_crossmod.h"
#include "bn6_navis.h"
#include "bytes.h"
#include "claims.h"
#include "crossmod_attacks.h"
#include "crossmod_kit.h"
#include "crossselect.h"
#include "emu.h"
#include "free_space.h"
#include "hook.h"
#include "rom.h"
#include "rom_hack_parts.h"
#include "soullook.h"
#include "soulpower.h"
#include "thumb_reloc.h"
#include "xattack_grow.h"

#define BUS          0x08000000u
#define FACE_SIZE    0x180u   /* (CROSSMOD_FACE_BYTES: its right end past 0x100) */
#define PAL_SIZE     0x20u
#define FACE         0x78u     /* his face's number, past every face BN6 or an install has, */
#define FACE_TIRED   5u        /* ... and what BN6 adds to a Cross's once it is worn out */
#define MOST         CROSSSELECT_CUSTOMS
#define HERO         MOST      /* the run's character's place past theirs, on no form but MegaMan's */
#define HERO_FACE    (FACE + FACE_TIRED + MOST)
#define FACES        (HERO_FACE + FACE_TIRED + 1)
_Static_assert(FACE_TIRED >= MOST, "a worn out face is another Cross's");
#define FACE_AT      FREE_END
#define FACES_AT     (FACE_AT + MOST * FACE_SIZE)
#define FACE_PALS_AT ((FACES_AT + 4u * FACES + 15u) & ~15u)
#define CHIPS_AT     (FACE_PALS_AT + PAL_SIZE * FACES)   /* chips_code */
#define CHIPS_SIZE   0x60u
#define BUBBLE_AT    (CHIPS_AT + CHIPS_SIZE)             /* bubble_code */
#define BUBBLE_SIZE  0x40u
#define ROLL_AT      (BUBBLE_AT + BUBBLE_SIZE)           /* crossmod_attacks.h's */
#define WAVE_AT      (ROLL_AT + ROLL_SIZE)
#define KIT_AT       (WAVE_AT + WAVE_SIZE)               /* crossmod_kit.h's */
#define ARMS_AT      ((KIT_AT + KIT_SIZE + 15u) & ~15u)   /* where each one's arm is, as BN6 keeps them */
#define WAVE_SPRITE_AT ((ARMS_AT + (MOST + 1) * BN6_ARM_RECORD + 15u) & ~15u)
#define SPRITE_AT    ((WAVE_SPRITE_AT + WAVE_SPRITE_SIZE + 15u) & ~15u)
#define SPRITE       0xF0u     /* the first's number among BN6's MegaMen (list 0), past them all */
#define SLASHES      3u        /* SlashCross's form, a sword's where BN6 asks by it */
/* His, past theirs, each where it always is: a checkpoint's state names his field's sprite */
#define HERO_AT      (FREE_END + 0x86000u)
#define HERO_FACES_ROOM 0x1000u
#define HERO_MUG_AT  (HERO_AT + CROSSMOD_HERO_FIELD)
#define HERO_FACE_AT (HERO_MUG_AT + CROSSMOD_HERO_MUG)
#define HERO_BATTLE_AT (HERO_FACE_AT + HERO_FACES_ROOM)
#define HERO_EFFECTS_AT (HERO_BATTLE_AT + CROSSMOD_HERO_BATTLE)
_Static_assert(!CROSSMOD_ROOM || HERO_EFFECTS_AT + CROSSMOD_EFFECTS <= FREE_END + CROSSMOD_ROOM, "the character's sprites past the room");
#define MATE_AT      (HERO_EFFECTS_AT + CROSSMOD_EFFECTS)
_Static_assert(!CROSSMOD_ROOM || MATE_AT + CROSSMOD_MATE_ROOM <= FREE_END + CROSSMOD_ROOM, "a buddy's sprite past the room");
#define HERO_NAME_AT (HERO_BATTLE_AT - 0x10u)   /* past his faces */
#define CHANGES_MOST (CROSSMOD_ROOM ? 400 : 1)
#define ICON_SINKS   6        /* a chip's icon is this much lower in the top row, and past it */
#define ICON_ASIDE   20u      /* ... this much before his face */
#define FORMS        (2 * BN6_FORM_CROSS_BEAST)

static struct { uint32_t at; uint8_t len, was[32]; } changes[CHANGES_MOST];
static int nchanges, nbase, ninstall;   /* (the first `nbase` for good, to `ninstall` the run's character's, the rest the places' they stand in) */
static struct { bool in, sword, armed, combo; uint8_t charged, chips, rate; int slash; uint8_t face; CrossmodReach reach; uint32_t sprite; } own[MOST + 1];
static uint32_t room_at = SPRITE_AT;   /* the next sprite's */
static bool tinted[BN6_FORM_CROSS_BEAST];   /* the Crosses the character wears in his own body */
static int8_t on[FORMS];         /* the one on each form, 1 on, 0 none: his Cross's, and his Beast Out's */
static uint8_t moods[CROSSMOD_MOODS_SHOWN];   /* the character's face of each, 0 MegaMan's */
static uint16_t listed;
static uint32_t letters, named_back[HOOK_CORES];   /* his name's, 0 MegaMan's; where the line goes on that it is being read for */

size_t crossmod_room(void) { return CROSSMOD_ROOM && HERO_AT > room_at ? HERO_AT - room_at : 0; }

/* ---- what changes in the ROM's own bytes ---- */

static void was(uint32_t at, size_t len) {
	for (; len && nchanges < CHANGES_MOST; ++nchanges) {
		size_t n = len > sizeof changes[0].was ? sizeof changes[0].was : len;
		changes[nchanges].at = at;
		changes[nchanges].len = (uint8_t)n;
		for (size_t i = 0; i < n; ++i) changes[nchanges].was[i] = emu_read8(at + (uint32_t)i);
		at += (uint32_t)n;
		len -= n;
	}
}

static void change(uint32_t at, const void *now, size_t len) {
	was(at, len);
	emu_write(at, now, len);
}

static void change32(uint32_t at, uint32_t v) {
	uint8_t b[4];
	put32(b, v);
	change(at, b, sizeof b);
}

void crossmod_strip(uint8_t *rom, size_t size) {
	if (nchanges && size > FREE_END - BUS) memset(rom + (FREE_END - BUS), 0xFF, size - (FREE_END - BUS));
	for (int i = nchanges - 1; i >= 0; --i)
		if (changes[i].at - BUS + changes[i].len <= size) memcpy(rom + (changes[i].at - BUS), changes[i].was, changes[i].len);
}

/* ---- the hooks ---- */

static bool (*is_mate)(uint32_t object);

/* whether `object` is a buddy, MegaMan's side's and none of his (buddy_field.h) */
static bool mate(uint32_t object) { return is_mate && is_mate(object); }

/* the one whose form `f` is, -1 none; and whose Cross's alone */
static int whose(uint32_t f) { return f < FORMS ? on[f] - 1 : -1; }
static int whose_cross(uint32_t f) { return f < BN6_FORM_CROSS_BEAST ? whose(f) : -1; }

/* the form of the side `object` is on; a buddy's past them all, for he wears none and is not the run's character */
static uint32_t form_of(uint32_t object) {
	if (mate(object)) return FORMS;
	return hook_read8(BN6_BATTLE_NAVI + (hook_read8(object + BN6_T1_ALLIANCE) & 1u) * BN6_BATTLE_NAVI_SIZE + BN6_NAVI_FORM);
}

/* (r2 the list's offset, r3 the sprite's by its number, r4 the list) */
static HookAct sprite_of(HookRegs *r, void *user) {
	(void)user;
	uint32_t k = r->r[3] / 4 - SPRITE, wave = wave_sprite_of(r);
	if (!r->r[2] && mate(hook_read32(r->sp + 4))) wave = MATE_AT;
	if (!wave) wave = kit_sprite_of(r);
	if (wave) {
		r->r[0] = wave;
		r->r[12] = BN6_SPRITE_WORD_NEXT | 1;
		return HOOK_JUMP;
	}
	if (r->r[2] || k > HERO || !own[k].in) return HOOK_CONTINUE;
	r->r[0] = own[k].sprite;
	r->r[12] = BN6_SPRITE_WORD_NEXT | 1;
	return HOOK_JUMP;
}

/* the one MegaMan is as form `f`, in a Cross in his own body too, -1 himself */
static int body_of(uint32_t f) { return f < BN6_FORM_CROSS_BEAST && tinted[f] && !on[f] ? HERO : whose_cross(f); }

/* (r1 the sprite's number: where its arm is, his own. By a name, BN6_ARM_POINTS, MegaMan's is 0 whatever he wears, r5 his side) */
static HookAct arm_row(HookRegs *r, void *user) {
	(void)user;
	uint32_t k = r->r[1] - SPRITE;
	if (!r->r[1] && r->r[5] < 2) k = (uint32_t)body_of(hook_read8(BN6_BATTLE_NAVI + r->r[5] * BN6_BATTLE_NAVI_SIZE + BN6_NAVI_FORM));
	if (k > HERO) return HOOK_CONTINUE;
	r->r[0] = ARMS_AT + k * BN6_ARM_RECORD;
	r->r[12] = BN6_ARM_ROW_DONE | 1;
	return HOOK_JUMP;
}

/* (r0 or r1, by `user`, the form BN6 is about to know a Cross's own power by: none of the old one's; a sword where it asks for one) */
static HookAct no_power(HookRegs *r, void *user) {
	uint32_t *f = &r->r[*(const uint8_t *)user & 7];
	int k = whose(*f);
	if (k >= 0) *f = own[k].sword && *(const uint8_t *)user & BN6_CROSSMOD_SWORD ? SLASHES : 0;
	return HOOK_CONTINUE;
}

/* (r4 the chip, r5 who uses it: the bonus by the form, r6 it and r7 its mark) */
static HookAct chip_bonus(HookRegs *r, void *user) {
	(void)user;
	int k = whose_cross(form_of(r->r[5]));
	if (k < 0 || k == HERO) return HOOK_CONTINUE;
	uint32_t chip = hook_read32(BN6_CHIP_RECORDS_REF) + BN6_CHIP_RECORD_SIZE * r->r[4];
	uint8_t flags = hook_read8(chip + 9);
	if (own[k].sword && hook_read8(chip + 6) == BN6_ELEMENT_SWORD && (flags & 3) == 2) r->r[6] += 50;
	r->r[12] = BN6_CHIP_BONUS_DONE | 1;
	return HOOK_JUMP;
}

/* (r4 the form crossed into: no Navi of the ROM's comes up behind him) */
static HookAct no_summon(HookRegs *r, void *user) {
	(void)user;
	int k = whose_cross(r->r[4]);
	if (k < 0 || k == HERO) return HOOK_CONTINUE;
	r->r[12] = BN6_CROSS_SUMMON_NEXT | 1;
	return HOOK_JUMP;
}

/* (r5 he, r7 his attack, a sword's swing begun: the charged one his own) */
static HookAct own_slash(HookRegs *r, void *user) {
	(void)user;
	int k = whose_cross(form_of(r->r[5]));
	if (k >= 0 && own[k].slash >= 0 && hook_read8(r->r[7] + 3) == 0x10 && hook_read8(r->r[7] + 2) == 0x80)
		hook_write8(r->r[5] + BN6_T1_ANIM, (uint8_t)own[k].slash);
	return HOOK_CONTINUE;
}

/* His name read where a line of BN6's has MegaMan, then the line from there on (`user` the register it is read by) */
static HookAct own_name(HookRegs *r, void *user) {
	static const uint8_t megaman[CROSSMOD_CALLED] = { 0x17, 0x2A, 0x2C, 0x26, 0x17, 0x26, 0x33 };
	uint32_t *at = &r->r[(uintptr_t)user], *back = &named_back[hook_slot()];
	if (!letters) return HOOK_CONTINUE;
	if (*at == HERO_NAME_AT + letters && *back) *at = *back;
	for (uint32_t i = 0; i < CROSSMOD_CALLED; ++i)
		if (hook_read8(*at + i) != megaman[i]) return HOOK_CONTINUE;
	*back = *at + CROSSMOD_CALLED;
	*at = HERO_NAME_AT;
	return HOOK_CONTINUE;
}

/* (r5 he, r0 the record of the chip A is held on: a sword's or a Null one that stops no time charges for him) */
static HookAct chip_charges(HookRegs *r, void *user) {
	(void)user;
	int k = whose_cross(form_of(r->r[5]));
	if (k < 0 || !own[k].chips) return HOOK_CONTINUE;
	uint8_t element = hook_read8(r->r[0] + 6);
	bool yes = ((element == BN6_ELEMENT_SWORD && own[k].chips == BN6_POWER_UNUSED) || (element == BN6_ELEMENT_NULL && !own[k].combo)) && (hook_read8(r->r[0] + 9) & 3) == 2;
	r->r[12] = (yes ? BN6_CHARGE_YES : BN6_CHARGE_NO) | 1;
	return HOOK_JUMP;
}

/* (r5 he, r7 his attack: MegaMan's charged shot, its damage set at BN6's 10 an Attack) */
static HookAct shot_strength(HookRegs *r, void *user) {
	(void)user;
	int k = whose_cross(form_of(r->r[5]));
	if (k >= 0 && own[k].rate) hook_write16(r->r[7] + 8, (uint16_t)(hook_read16(r->r[7] + 8) * own[k].rate / 10));
	return HOOK_CONTINUE;
}

/* (r5 he, about to flash as he shoots: the arm is in his pictures, and no other's goes over it) */
static HookAct own_arm(HookRegs *r, void *user) {
	(void)user;
	int k = body_of(form_of(r->r[5]));
	if (k < 0 || !own[k].armed) return HOOK_CONTINUE;
	r->r[12] = BN6_ARM_FLASH_NONE | 1;
	return HOOK_JUMP;
}

/* (r4 a chip's icon, r0 its left and r1 its top: there is no room for it between a tall one's head in the top row and the gauge,
 * and it goes before his face) */
static HookAct own_icon(HookRegs *r, void *user) {
	(void)user;
	uint32_t he = hook_read32(r->r[4] + BN6_CHIP_ICON_OF);
	int over = BN6_GAUGE_BOTTOM - (int32_t)r->r[1];
	if (over <= 0 || hook_read8(he + BN6_T1_ALLIANCE) || (!own[HERO].in && body_of(form_of(he)) < 0)) return HOOK_CONTINUE;
	r->r[1] = BN6_GAUGE_BOTTOM;
	if (over > ICON_SINKS) r->r[0] += ICON_ASIDE;
	return HOOK_CONTINUE;
}

/* (r5 what goes with an arm, set up: a blade, which BN6 draws where MegaMan's hand is, in his) */
static HookAct own_blade(HookRegs *r, void *user) {
	(void)user;
	uint32_t row = hook_read8(r->r[5] + 4), he = hook_read32(r->r[5] + BN6_ARM_EFFECT_OF), ai = hook_read32(he + BN6_T1_AI_DATA);
	if (row != BN6_ARM_EFFECT_BLADE && row - BN6_ARM_EFFECT_BLADES > 3) return HOOK_CONTINUE;
	/* (MegaMan alone: a player's, the first of them) */
	if (hook_read8(ai) != 2 || hook_read8(ai + 1)) return HOOK_CONTINUE;
	int k = body_of(form_of(he));
	if (k < 0) return HOOK_CONTINUE;
	int x = own[k].reach.blade_x * ((hook_read8(he + BN6_T1_ALLIANCE) ^ hook_read8(he + BN6_T1_FLIP)) & 1 ? -65536 : 65536);
	hook_write32(r->r[5] + BN6_ARM_EFFECT_X, hook_read32(r->r[5] + BN6_ARM_EFFECT_X) + (uint32_t)x);
	hook_write32(r->r[5] + BN6_ARM_EFFECT_UP, hook_read32(r->r[5] + BN6_ARM_EFFECT_UP) + (uint32_t)(own[k].reach.blade * 65536));
	return HOOK_CONTINUE;
}

/* (r4 the face about to be shown, r0 the window's right end: his own) */
static HookAct face_end(HookRegs *r, void *user) {
	(void)user;
	uint32_t k = r->r[4] - FACE, mood = r->r[4] - HERO_FACE;
	if (mood == FACE_TIRED) mood = 0;   /* (his in a Cross worn out) */
	if (mood < CROSSMOD_MOODS_SHOWN && own[HERO].in) r->r[0] = HERO_FACE_AT + mood * FACE_SIZE + 0x100;
	if (k >= FACE_TIRED) k -= FACE_TIRED;
	if (k < MOST && own[k].in) r->r[0] = FACE_AT + k * FACE_SIZE + 0x100;
	return HOOK_CONTINUE;
}

/* (where MegaMan is in no form, r5 he, r4 his AI data: his charged shot's power attack kept in it, and a held chip's in r0: the
 * run's character's) */
static HookAct plain_charged(HookRegs *r, void *user) {
	(void)user;
	if (on[0] && own[HERO].charged && !mate(r->r[5])) hook_write8(r->r[4] + 7, own[HERO].charged);
	return HOOK_CONTINUE;
}

static HookAct plain_chips(HookRegs *r, void *user) {
	(void)user;
	if (on[0] && own[HERO].chips && !mate(r->r[5])) r->r[0] = own[HERO].chips;
	return HOOK_CONTINUE;
}

/* (... and B and Left's, r0: his own shield, in a Shield's and a Reflect's place too: BN6's AntiDmg is another thing) */
static HookAct plain_left(HookRegs *r, void *user) {
	(void)user;
	if (on[0] && !mate(r->r[5]) && (r->r[0] == 0xFF || r->r[0] == BN6_POWER_REFLECT) && kit_shields(HERO)) r->r[0] = BN6_POWER_SHIELD;
	return HOOK_CONTINUE;
}

/* (r7 a held chip's attack as it is set up, r0 its family) */
static HookAct chips_set(HookRegs *r, void *user) {
	(void)user;
	kit_combo_set(r);
	return HOOK_CONTINUE;
}

/* (r0 MegaMan's face by his mood, r1 his form, in none: his own of it where he has one) */
static HookAct mood_face(HookRegs *r, void *user) {
	(void)user;
	if (on[0] && !r->r[1] && r->r[0] < CROSSMOD_MOODS_SHOWN && moods[r->r[0]]) r->r[0] = moods[r->r[0]];
	return HOOK_CONTINUE;
}

/* (r7 the form as the Custom screen sets up: DustCross's button is not his) */
static HookAct no_button(HookRegs *r, void *user) {
	(void)user;
	if (whose(r->r[7]) < 0) return HOOK_CONTINUE;
	r->r[12] = BN6_CROSSMOD_NO_BUTTON | 1;
	return HOOK_JUMP;
}

static bool hooks(void) {
	static const struct { uint32_t at; uint8_t reg; } powers[] = BN6_CROSSMOD_POWERS;
	bool ok = emu_hook(BN6_SPRITE_WORD, sprite_of, NULL) && emu_hook(BN6_ARM_ROW_READ, arm_row, NULL) && emu_hook(BN6_ARM_EFFECT_SET, own_blade, NULL) &&
		emu_hook(BN6_CHIP_ICON_PUT, own_icon, NULL) &&
		emu_hook(BN6_CHIP_BONUS_BY_FORM, chip_bonus, NULL) && emu_hook(BN6_CROSS_SUMMON_AT, no_summon, NULL) &&
		emu_hook(BN6_CROSSMOD_BUTTON, no_button, NULL);
	for (size_t i = 0; ok && i < sizeof powers / sizeof *powers; ++i) ok = emu_hook(powers[i].at, no_power, (void *)(uintptr_t)&powers[i].reg);
	for (uint32_t twin = 0; ok && twin <= BN6_PLAIN_TWIN; twin += BN6_PLAIN_TWIN)
		ok = emu_hook(BN6_PLAIN_CHARGED + twin, plain_charged, NULL) && emu_hook(BN6_PLAIN_CHIPS + twin, plain_chips, NULL) &&
			emu_hook(BN6_PLAIN_CHIPS_NULL + twin, plain_chips, NULL) && emu_hook(BN6_PLAIN_LEFT + twin, plain_left, NULL);
	return ok && emu_hook(BN6_SWING_BEGUN, own_slash, NULL) && emu_hook(BN6_CHARGE_TEST_ELEMENT, chip_charges, NULL) &&
		emu_hook(BN6_SHOT_STRENGTH, shot_strength, NULL) && emu_hook(BN6_ARM_FLASH, own_arm, NULL) &&
		emu_hook(BN6_FACE_END_SENT, face_end, NULL) && emu_hook(BN6_FACE_BY_MOOD, mood_face, NULL) &&
		emu_hook(BN6_CHAT_LETTER, own_name, (void *)4) && emu_hook(BN6_CHAT_LETTER_TWIN, own_name, (void *)4) &&
		emu_hook(BN6_NOTE_LETTER, own_name, (void *)0);
}

/* ---- the tables ---- */

/* Power attack `id` a routine of ours at `at`, its charge times `held` and `less` fewer a Charge */
static void power_put(uint32_t id, uint32_t at, int held, int less) {
	uint8_t row[BN6_CHARGE_ROW];
	for (size_t i = 0; i < sizeof row; i += 2) put16(row + i, (uint16_t)(held - less * (int)(i / 2)));
	claims_begin(SOULPOWER_CLAIMS);   /* (the two tables, the Souls' where they have grown them) */
	change32(emu_read32(BN6_POWER_ATTACKS_REF) + 4 * id, at | 1);
	change(emu_read32(BN6_CHARGE_TIMES_REF) + BN6_CHARGE_ROW * id, row, sizeof row);
	claims_end();
}


/* A held chip's attack, a power attack of ours in the place of one that does nothing: the chip used as SlashCross's are
 * (0x08011CB4), then a sword's a LifeSword swung twice, 50 and 15 more an Attack each, another's a cannon's burst, 80 and 10 */
static void chips_code(void) {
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
		0xBD10,                   /* 4C pop {r4,pc}: chips_set */
		0x4718,                   /* 4E bx r3 */
	};
	static const uint32_t calls[] = { BN6_CHIP_USE, BN6_CHIP_RECORD_OF, BN6_POWER_BY_ATTACK };
	static const uint8_t bls[] = { 0x06, 0x0E, 0x22 };
	_Static_assert(sizeof code == 0x50 && sizeof code + sizeof calls <= CHIPS_SIZE, "the chips' routine past its room");
	uint8_t out[CHIPS_SIZE] = { 0 };
	for (size_t i = 0; i < sizeof code / sizeof *code; ++i) put16(out + 2 * i, code[i]);
	for (size_t i = 0; i < sizeof bls; ++i) {
		put32(out + sizeof code + 4 * i, calls[i] | 1);
		thumb_bl_write(out, bls[i], CHIPS_AT, CHIPS_AT + 0x4E);
	}
	emu_write(CHIPS_AT, out, sizeof out);
	if (!emu_hook(CHIPS_AT + 0x4C, chips_set, NULL)) fprintf(stderr, "crossmod: a held sword's hook found no place\n");
	power_put(BN6_POWER_UNUSED, CHIPS_AT, BN6_CROSSMOD_CHIPS_HELD, 0);
}

/* BN4's Bubbler is there to play: its chips' spread shot, the first of their families */
static bool bubbler(void) {
	return emu_read32(BN6_ATTACK_FAMILIES_REF) == XATTACK_TABLE && emu_read32(xattack_entry(XATTACK_BN4)) != (XATTACK_STUB | 1);
}

/* Its charge, as BN4's AquaSoul sets up his (0x0800CF42), the shot the chip's (kind 4, a burst one panel behind): the mod's
 * own 20 and 10 an Attack, held 65 frames, 5 fewer a Charge */
static void bubble_code(void) {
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
	uint8_t out[BUBBLE_SIZE] = { 0 };
	for (size_t i = 0; i < sizeof code / sizeof *code; ++i) put16(out + 2 * i, code[i]);
	put32(out + sizeof code, BN6_NAVI_STAT | 1);
	thumb_bl_write(out, 0x06, BUBBLE_AT, BUBBLE_AT + 0x2E);
	emu_write(BUBBLE_AT, out, sizeof out);
	power_put(BN6_POWER_UNUSED2, BUBBLE_AT, 65, 5);
}

/* Hell's Rolling for a chip held, and the poison wave (false where it cannot be), its charge the plain shot's */
static void roll_put(void) {
	uint8_t code[ROLL_SIZE];
	roll_code(code, ROLL_AT);
	emu_write(ROLL_AT, code, sizeof code);
	power_put(BN6_POWER_UNUSED3, ROLL_AT, BN6_CROSSMOD_ROLL_HELD, 0);
}

static bool wave_put(void) {
	uint8_t code[WAVE_SIZE];
	claims_begin(CROSSMOD_CLAIMS);
	bool in = wave_install(WAVE_SPRITE_AT);
	claims_end();
	if (!in) return false;
	wave_code(code, WAVE_AT);
	emu_write(WAVE_AT, code, sizeof code);
	power_put(BN6_POWER_UNUSED4, WAVE_AT, 100, 10);
	return true;
}

/* BN6's faces and their colours in tables with room for ours after them, once */
static void faces_grow(void) {
	static uint8_t table[4 * FACES], pals[PAL_SIZE * FACES];
	uint32_t had = emu_read32(BN6_FACES_REF), colours = emu_read32(BN6_FACE_PALS_REF);
	if (had == FACES_AT) return;
	for (uint32_t f = 0; f < FACES; ++f) put32(table + 4 * f, f >= FACE ? FACE_AT : emu_read32(had + 4 * f));
	for (uint32_t b = 0; b < sizeof pals; ++b) pals[b] = emu_read8(colours + b);
	emu_write(FACES_AT, table, sizeof table);
	emu_write(FACE_PALS_AT, pals, sizeof pals);
	claims_begin(SOULLOOK_CLAIMS);   /* (its two words, turned to a table grown again) */
	change32(BN6_FACES_REF, FACES_AT);
	change32(BN6_FACE_PALS_REF, FACE_PALS_AT);
	claims_end();
}

/* face `f`, drawn from `at` in `pal` */
static void face_is(uint32_t f, uint32_t at, const uint8_t *pal) {
	emu_write32(FACES_AT + 4 * f, at);
	emu_write(FACE_PALS_AT + PAL_SIZE * f, pal, PAL_SIZE);
}

static void face_put(uint32_t k, const CrossmodPut *put) {
	faces_grow();
	emu_write(FACE_AT + k * FACE_SIZE, put->face, FACE_SIZE);
	face_is(FACE + k, FACE_AT + k * FACE_SIZE, put->face_pal);
	face_is(FACE + k + FACE_TIRED, FACE_AT + k * FACE_SIZE, put->face_pal);
}

/* form `f`'s byte in a table by form */
static void byte_put(uint32_t table, uint32_t f, uint8_t v) { change(table + f, &v, 1); }
static uint8_t byte_of(uint32_t table, uint32_t f) { return emu_read8(table + f); }
static void as_form(uint32_t table, uint32_t f, uint32_t other) { change32(table + 4 * f, emu_read32(table + 4 * other)); }

/* BN6's own of each charged attack, 0 his form's */
static uint8_t power_of(CrossmodCharged c) {
	static const uint8_t powers[] = { [CROSSMOD_SLASH] = BN6_POWER_SLASH, [CROSSMOD_SHOOTING] = BN6_POWER_BASS_GOLD, [CROSSMOD_ROLLING] = BN6_POWER_BASS_SILVER,
		[CROSSMOD_BUBBLER] = BN6_POWER_UNUSED2, [CROSSMOD_WAVE] = BN6_POWER_UNUSED4 };
	if (c == CROSSMOD_BUBBLER && !bubbler()) return 0;
	return powers[c];
}

/* what he does and what hurts him: form `as`'s, but for what his kind gives, and in his Cross (`moves`) his own charges */
static void rules(uint32_t f, uint32_t as, int k, bool moves) {
	uint8_t loadout[BN6_FORM_LOADOUT_SIZE];
	for (uint32_t i = 0; i < sizeof loadout; ++i) loadout[i] = emu_read8(BN6_FORM_LOADOUTS + BN6_FORM_LOADOUT_SIZE * as + i);
	if (moves && own[k].charged) loadout[BN6_LOADOUT_CHARGED] = own[k].charged;
	if (moves && own[k].chips) loadout[BN6_LOADOUT_CHIPS] = loadout[BN6_LOADOUT_CHIPS_NULL] = own[k].chips;
	if (moves && kit_shields(k)) loadout[BN6_LOADOUT_LEFT] = BN6_POWER_SHIELD;
	change(BN6_FORM_LOADOUTS + BN6_FORM_LOADOUT_SIZE * f, loadout, sizeof loadout);
	byte_put(BN6_FORM_ELEMENTS, f, 0);
	byte_put(BN6_FORM_WEAKNESSES, f, BN6_WEAK_BREAKER);
	byte_put(BN6_FORM_BUSTER_BONUS, f, !own[k].sword);
	as_form(BN6_FORM_PASSIVES, f, as);
	as_form(BN6_FORM_PASSIVES_COLL, f, as);
}

/* how he looks: MegaMan's sprite `sprite` in its own colours, no overlay (as in Beast Out, which has none) */
static void looks(uint32_t f, uint8_t sprite, uint8_t face) {
	byte_put(BN6_FORM_SPRITES, f, sprite);
	byte_put(BN6_FORM_PALETTES, f, 0);
	byte_put(BN6_FORM_MUGSHOTS, f, face);
	as_form(BN6_FORM_OVERLAYS, f, BN6_FORM_BEAST);
	as_form(BN6_FORM_OVERLAYS_END, f, BN6_FORM_BEAST);
}

/* His Cross, and Beast Out in it: MegaMan's plain one, which a hack's Crosses all look like already (its own two, by the Cross) */
static void tables(int k, uint32_t form, uint32_t beast) {
	const RomHack *hack = rom_hack_with(HACK_CROSSES);
	rules(form, 0, k, true);
	looks(form, (uint8_t)(SPRITE + (uint32_t)k), own[k].face);
	rules(beast, hack ? hack->mark : BN6_FORM_BEAST, k, false);
	if (!hack) looks(beast, byte_of(BN6_FORM_SPRITES, BN6_FORM_BEAST), byte_of(BN6_FORM_MUGSHOTS, BN6_FORM_BEAST));
}

/* The code as it is in Gregar and its hacks where the hooks go */
static bool expected(void) {
	static const struct { uint32_t at; uint16_t code; } words[] = BN6_CROSSMOD_CODE;
	for (size_t i = 0; i < sizeof words / sizeof *words; ++i)
		if (rom_u16(words[i].at - BUS) != words[i].code) {
			fprintf(stderr, "crossmod: BN6's code at %08X is not as expected: no custom Cross\n", (unsigned)words[i].at);
			return false;
		}
	return true;
}

/* the code his attacks need, once each; an attack that cannot be put in is none of his */
static void attacks_code(int k) {
	static bool chips, rolls, bubbles;
	static int waves;   /* (0 not tried, 1 in, -1 cannot be) */
	if (own[k].chips == BN6_POWER_UNUSED && !chips) { chips_code(); chips = true; }
	if (own[k].chips == BN6_POWER_UNUSED3 && !rolls) { roll_put(); rolls = true; }
	if (own[k].charged == BN6_POWER_UNUSED2 && !bubbles) { bubble_code(); bubbles = true; }
	if (own[k].charged != BN6_POWER_UNUSED4) return;
	if (!waves) waves = wave_put() ? 1 : -1;
	if (waves < 0) own[k].charged = 0;
}

/* Where BN6 draws on the k-th: MegaMan's points, those over his head and those of his arm held out moved to his (the rest are at
 * the panel or before his mouth) */
static void arms_put(int k, CrossmodReach reach) {
	uint8_t rec[BN6_ARM_RECORD];
	const uint32_t from = emu_read32(BN6_ARM_LISTS);
	for (uint32_t i = 0; i < sizeof rec; ++i) rec[i] = emu_read8(from + i);
	for (uint32_t p = BN6_ARM_POINT_ICON; p < sizeof rec / 2; ++p) {
		int up = (int8_t)rec[2 * p + 1];
		if (p < BN6_ARM_POINT_ICON + 3) up += reach.head;
		else if (up >= 20 && up <= 30) up += reach.arm;
		rec[2 * p + 1] = (uint8_t)up;
	}
	emu_write(ARMS_AT + (uint32_t)k * BN6_ARM_RECORD, rec, sizeof rec);
}

static int fights_as(uint32_t object) { return whose_cross(form_of(object)); }
static int drawn_as(uint32_t object) { return body_of(form_of(object)); }

/* his own moves, his sparks and his shield in the air from `at` on (up to `most` bytes): where they end */
static uint32_t kit_put(int k, const CrossmodPut *put, uint32_t at, uint32_t most) {
	static int there;   /* (0 not tried, 1 in, -1 cannot be) */
	const CrossmodSprite *of[2] = { put->thrown, put->sparks };
	CrossmodKit kit = { .slash = put->sprite->slash };
	uint32_t *to[2] = { &kit.thrown, &kit.sparks };
	const uint32_t end = at + most;
	bool any = of[0] || of[1];
	memcpy(kit.moves, put->sprite->moves, sizeof kit.moves);
	for (int i = 0; i < CROSSMOD_MOVES; ++i) any |= kit.moves[i].anim > 0;
	if (any && !there) {
		claims_begin(CROSSMOD_CLAIMS);
		there = kit_install(KIT_AT, fights_as, drawn_as) ? 1 : -1;
		claims_end();
	}
	if (!any || there < 0) { kit_known(k, NULL); return at; }
	for (int i = 0; i < 2; ++i) {
		if (!of[i] || of[i]->size > end - at) continue;
		emu_write(at, of[i]->data, of[i]->size);
		*to[i] = at;
		at = (at + (uint32_t)of[i]->size + 15u) & ~15u;
	}
	kit_known(k, &kit);
	return at;
}

/* what the hooks and the tables are to know of the k-th, his sprite at `at`; his charges' own code with him */
static void known(int k, const CrossmodPut *put, uint32_t at) {
	emu_write(at, put->sprite->data, put->sprite->size);
	own[k].in = true;
	own[k].sword = put->kind == CROSSMOD_SWORD;
	own[k].charged = power_of(put->charged);
	own[k].rate = put->rate;
	own[k].combo = put->chips == CROSSMOD_HELD_COMBO && kit_combo(k);
	own[k].chips = put->chips == CROSSMOD_HELD_CHIPS || own[k].combo ? BN6_POWER_UNUSED : put->chips == CROSSMOD_HELD_ROLLING ? BN6_POWER_UNUSED3 : 0;
	own[k].armed = put->armed;
	own[k].slash = own[k].sword ? put->sprite->slash : -1;
	own[k].sprite = at;
	own[k].reach = put->reach;
	arms_put(k, put->reach);
	attacks_code(k);
}

/* whether any can be put in, the hooks in their places */
static bool ready(void) {
	static int hooked;   /* (0 not tried, 1 every one in its place, -1 not) */
	if (!CROSSMOD_ROOM || !R.data || !emu_ready() || !expected()) return false;
	if (!hooked) {
		claims_begin(CROSSMOD_CLAIMS);
		hooked = hooks() ? 1 : -1;
		claims_end();
	}
	/* (they answer to a form none has yet: with one refused nothing of him plays) */
	return hooked > 0;
}

bool crossmod_install(int k, const CrossmodPut *put) {
	if (k < 0 || k >= MOST || own[k].in || put->sprite->size > crossmod_room() || !ready()) return false;
	const uint32_t past = (room_at + (uint32_t)put->sprite->size + 15u) & ~15u, left = HERO_AT > past ? HERO_AT - past : 0;
	const uint32_t end = kit_put(k, put, past, left);
	known(k, put, room_at);
	own[k].face = put->face ? (uint8_t)(FACE + (uint32_t)k) : byte_of(BN6_FORM_MUGSHOTS, 0);
	room_at = end;
	if (put->face) face_put((uint32_t)k, put);
	nbase = ninstall = nchanges;
	crossselect_custom(k, put->row, put->row_pal);
	return true;
}

/* the ROM's own back where it was changed since the first `n` */
static void back_to(int n) {
	while (nchanges > n) {
		--nchanges;
		emu_write(changes[nchanges].at, changes[nchanges].was, changes[nchanges].len);
	}
}

/* ... where the custom Crosses stood */
static void leave(void) {
	memset(on + 1, 0, sizeof on - sizeof *on);
	crossselect_customs_out();
	back_to(ninstall);
}

/* One of the ROM's own five that is not listed nor taken, the last of them, DustCross's form if there is no other: with those
 * listed five at most there always is one, and none is the Souls' form (soulproxy.h: a hack whose own five play has no Souls) */
static int place_for(uint16_t five) {
	int place = -1;
	for (int i = 0; i < BN6_CROSS_ROWS; ++i)
		if (!(five >> i & 1) && crossselect_custom_at(i) < 0 && (place < 0 || rom_form_of_cross(i + 1) != BN6_CROSSMOD_DUST)) place = i;
	return place;
}

static void stand(int k, int cross) {
	uint32_t form = (uint32_t)rom_form_of_cross(cross + 1), beast = form + BN6_FORM_CROSS_BEAST;
	on[form] = on[beast] = (int8_t)(k + 1);
	for (int g = 0; g < 2; ++g) {
		was(crossselect_row_at(cross, g), CROSSSELECT_ROW_BYTES);
		was(crossselect_pal_at(cross, g), PAL_SIZE);
	}
	was(crossselect_flag_at(cross), 4);
	tables(k, form, beast);
	crossselect_custom_in(cross, k);
	if (nchanges == CHANGES_MOST) fprintf(stderr, "crossmod: more changed than can be put back\n");
}

void crossmod_listed(uint16_t five) {
	if (five == listed) return;
	/* (none of them listed before nor now: nothing stands anywhere) */
	bool any = (five | listed) >> CROSSSELECT_CUSTOM != 0;
	listed = five;
	if (!any) return;
	leave();
	/* (the last first, as the places go: listed in their order) */
	for (int k = MOST - 1; k >= 0; --k) {
		int cross = five >> (CROSSSELECT_CUSTOM + k) & 1 && own[k].in ? place_for(five) : -1;
		if (cross >= 0) stand(k, cross);
	}
}

/* ---- the run's character ---- */

/* sprite `s` in BN6's list where `word` names MegaMan's */
static void sprite_in(uint32_t word, uint32_t at, const CrossmodSprite *s, uint32_t most) {
	if (!s || s->size > most) return;
	emu_write(at, s->data, s->size);
	change32(word, at);
}

/* (MegaMan's byte in BN6_FORM_MUGSHOTS stays 0: with another the window keeps to it, 0x0801CB58, and asks no mood) */
static void hero_faces(const CrossmodHero *h) {
	for (uint32_t i = 0; i < CROSSMOD_MOODS_SHOWN; ++i) {
		if (!h->faces[i]) continue;
		emu_write(HERO_FACE_AT + i * FACE_SIZE, h->faces[i], FACE_SIZE);
		face_is(HERO_FACE + i, HERO_FACE_AT + i * FACE_SIZE, h->pals[i]);
		if (!i) face_is(HERO_FACE + FACE_TIRED, HERO_FACE_AT, h->pals[0]);
		moods[i] = (uint8_t)(HERO_FACE + i);
	}
}

/* The Crosses on him: his own body in each one's colour, in its palette past his others; what it does is the Cross's */
static void hero_crosses(const CrossmodSprite *s) {
	const size_t pals = crossmod_palettes(s);
	uint16_t plain[16], worn[16];
	uint32_t pixels[16] = { 0 };   /* (his pictures' tiles, two inks a byte, after his palettes) */
	for (size_t b = pals + PAL_SIZE * (CROSSMOD_TINTS_FROM + CROSSMOD_TINTS); b < s->size; ++b) ++pixels[s->data[b] & 15], ++pixels[s->data[b] >> 4];
	for (int i = 0; i < 16; ++i) plain[i] = get16(s->data + pals + 2 * (size_t)i);
	for (int c = 1; c <= CROSSMOD_TINTS; ++c) {
		if (!rom_cross_there(c)) continue;
		uint32_t f = (uint32_t)rom_form_of_cross(c);
		uint8_t pal[PAL_SIZE], at = (uint8_t)(CROSSMOD_TINTS_FROM + c - 1);
		crossmod_tint(plain, pixels, rom_cross_look(c).tint, worn);
		for (int i = 0; i < 16; ++i) put16(pal + 2 * i, worn[i]);
		emu_write(HERO_BATTLE_AT + (uint32_t)pals + PAL_SIZE * at, pal, sizeof pal);
		looks(f, SPRITE + HERO, moods[0] ? moods[0] : byte_of(BN6_FORM_MUGSHOTS, f));
		byte_put(BN6_FORM_PALETTES, f, at);
		tinted[f] = true;
	}
}

/* whoever is in MegaMan's place out of it */
static void hero_out(void) {
	/* (the Crosses listed find their places again with the next crossmod_listed) */
	leave();
	listed = 0;
	back_to(nbase);
	ninstall = nbase;
	on[0] = 0;
	own[HERO].in = false;
	kit_known(HERO, NULL);
	letters = 0;
	soullook_body(0, NULL);
	memset(moods, 0, sizeof moods);
	memset(tinted, 0, sizeof tinted);
}

bool crossmod_hero(const CrossmodHero *h) {
	const uint32_t field = emu_read32(BN6_LOOK_FIELD_WORD), mug = emu_read32(BN6_LOOK_MUGSHOT_WORD);
	hero_out();
	if (!h || h->put.sprite->size > CROSSMOD_HERO_BATTLE || !ready()) return false;
	kit_put(HERO, &h->put, HERO_EFFECTS_AT, CROSSMOD_EFFECTS);
	known(HERO, &h->put, HERO_BATTLE_AT);
	faces_grow();
	nbase = nchanges;
	on[0] = HERO + 1;
	byte_put(BN6_FORM_SPRITES, 0, SPRITE + HERO);
	as_form(BN6_FORM_OVERLAYS, 0, BN6_FORM_BEAST);
	as_form(BN6_FORM_OVERLAYS_END, 0, BN6_FORM_BEAST);
	hero_faces(h);
	hero_crosses(h->put.sprite);
	for (uint32_t w = 0; w < BN6_LOOK_STATUS_WORDS; ++w) change32(BN6_LOOK_STATUS_WORD + 4 * w, HERO_BATTLE_AT);
	if (h->battle) {
		change32(BN6_LOOK_FIELD_WORD, field);
		change32(BN6_LOOK_MUGSHOT_WORD, mug);
	} else {
		sprite_in(BN6_LOOK_FIELD_WORD, HERO_AT, h->field, CROSSMOD_HERO_FIELD);
		sprite_in(BN6_LOOK_MUGSHOT_WORD, HERO_MUG_AT, h->mug, CROSSMOD_HERO_MUG);
	}
	ninstall = nchanges;
	uint8_t name[0x10];   /* (a line's end after it, were the way back ever lost) */
	memset(name, 0xE6, sizeof name);
	memcpy(name, h->name, (size_t)h->letters);
	emu_write(HERO_NAME_AT, name, sizeof name);
	letters = (uint32_t)h->letters;
	return true;
}

uint32_t crossmod_body_at(void) { return HERO_BATTLE_AT; }
uint32_t crossmod_mate_at(void) { return MATE_AT; }

bool crossmod_mate(const CrossmodSprite *s, bool (*is_him)(uint32_t object)) {
	is_mate = NULL;
	if (!s || s->size > CROSSMOD_MATE_ROOM || !ready()) return false;
	emu_write(MATE_AT, s->data, s->size);
	is_mate = is_him;
	return true;
}

bool crossmod_body(const CrossmodBody *b, uint32_t form) {
	static const CrossmodPut plain = { .kind = CROSSMOD_BUSTER };   /* (no move past MegaMan's) */
	const uint32_t field = emu_read32(BN6_LOOK_FIELD_WORD), mug = emu_read32(BN6_LOOK_MUGSHOT_WORD);
	_Static_assert(sizeof b->arms == BN6_ARM_RECORD, "a body's arm points as BN6 keeps them");
	hero_out();
	if (b->sprite.size > CROSSMOD_HERO_BATTLE || !ready()) return false;
	CrossmodPut put = plain;
	put.sprite = &b->sprite;
	known(HERO, &put, HERO_BATTLE_AT);
	faces_grow();
	nbase = nchanges;
	/* (BN6's moods: as he is, angry, worried, Full Synchro, dark) */
	static const uint8_t of_mood[CROSSMOD_MOODS_SHOWN] = { 0, 0, 1, 2, 0 };
	for (uint32_t i = 0; i < (uint32_t)b->faces; ++i) {
		emu_write(HERO_FACE_AT + i * FACE_SIZE, b->face[i], FACE_SIZE);
		face_is(HERO_FACE + i, HERO_FACE_AT + i * FACE_SIZE, b->face_pal[i]);
	}
	if (b->faces) face_is(HERO_FACE + FACE_TIRED, HERO_FACE_AT, b->face_pal[0]);   /* (his in a Cross worn out) */
	for (int i = 0; b->faces && i < CROSSMOD_MOODS_SHOWN; ++i) moods[i] = (uint8_t)(HERO_FACE + (b->faces > 1 ? of_mood[i] : 0));
	/* (MegaMan's plain self too: he is in no form till the first Custom screen's OK) */
	on[0] = HERO + 1;
	byte_put(BN6_FORM_SPRITES, 0, SPRITE + HERO);
	as_form(BN6_FORM_OVERLAYS, 0, BN6_FORM_BEAST);
	as_form(BN6_FORM_OVERLAYS_END, 0, BN6_FORM_BEAST);
	if (form && b->moves) {
		change(BN6_FORM_LOADOUTS + BN6_FORM_LOADOUT_SIZE * form, b->moves->loadout, sizeof b->moves->loadout);
		byte_put(BN6_FORM_ELEMENTS, form, b->moves->element);
		byte_put(BN6_FORM_WEAKNESSES, form, b->moves->weakness);
		byte_put(BN6_FORM_BUSTER_BONUS, form, 0);
		as_form(BN6_FORM_PASSIVES, form, 0);
		as_form(BN6_FORM_PASSIVES_COLL, form, 0);
	}
	if (form) looks(form, SPRITE + HERO, b->faces ? moods[0] : byte_of(BN6_FORM_MUGSHOTS, form));
	soullook_body(form ? 0 : SPRITE + HERO, b->faces ? moods : NULL);
	claims_begin(SOULLOOK_CLAIMS);   /* (list 0's rows, the Souls' where they have grown them) */
	change(emu_read32(BN6_ARM_LISTS), b->arms, sizeof b->arms);
	claims_end();
	emu_write(ARMS_AT + HERO * BN6_ARM_RECORD, b->arms, sizeof b->arms);
	change32(BN6_LOOK_FIELD_WORD, field);
	change32(BN6_LOOK_MUGSHOT_WORD, mug);
	ninstall = nchanges;
	return true;
}

void crossmod_hero_gone(void) {
	crossmod_hero(NULL);
	uint32_t from = emu_read32(BN6_LOOK_FIELD_WORD) - BUS;
	if (CROSSMOD_ROOM && from < ROM_SIZE) emu_write(HERO_AT, R.data + from, ROM_SIZE - from < CROSSMOD_HERO_FIELD ? ROM_SIZE - from : CROSSMOD_HERO_FIELD);
}
