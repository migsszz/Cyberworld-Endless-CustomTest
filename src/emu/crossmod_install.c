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
#include "crossmod_hold.h"
#include "crossmod_kit.h"
#include "crossselect.h"
#include "emu.h"
#include "free_space.h"
#include "hook.h"
#include "rom.h"
#include "rom_hack_parts.h"
#include "soullook.h"
#include "soulpower.h"
#include "xattack_grow.h"

#define BUS          0x08000000u
#define FACE_SIZE    0x180u   /* (CROSSMOD_FACE_BYTES: its right end past 0x100) */
#define PAL_SIZE     0x20u
#define FACE         0x78u     /* his face's number, past every face BN6 or an install has, */
#define FACE_TIRED   5u        /* ... and what BN6 adds to a Cross's once it is worn out */
#define MOST         CROSSSELECT_CUSTOMS
#define HERO         MOST      /* the run's character's place past theirs, on no form but MegaMan's */
#define RIVAL        (HERO + 1)   /* ... and another's who fights MegaMan, past the run's */
#define HERO_FACE    (FACE + FACE_TIRED + MOST)
#define FACES        (HERO_FACE + FACE_TIRED + 1)
_Static_assert(FACE_TIRED >= MOST, "a worn out face is another Cross's");
#define FACE_AT      FREE_END
#define FACES_AT     (FACE_AT + MOST * FACE_SIZE)
#define FACE_PALS_AT ((FACES_AT + 4u * FACES + 15u) & ~15u)
#define CHIPS_AT     (FACE_PALS_AT + PAL_SIZE * FACES)   /* crossmod_attacks.h's, as the next three are */
#define BUBBLE_AT    (CHIPS_AT + CHIPS_SIZE)
#define ROLL_AT      (BUBBLE_AT + BUBBLE_SIZE)
#define WAVE_AT      (ROLL_AT + ROLL_SIZE)
#define KIT_AT       (WAVE_AT + WAVE_SIZE)               /* crossmod_kit.h's */
#define ARMS_AT      ((KIT_AT + KIT_SIZE + 15u) & ~15u)   /* where each one's arm is, as BN6 keeps them */
#define WAVE_SPRITE_AT ((ARMS_AT + (RIVAL + 1) * BN6_ARM_RECORD + 15u) & ~15u)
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
#define ICON_UNSEEN  0xB0u    /* under the screen's 160 lines */
#define ICON_ASIDE   20u      /* ... this much before his face */
#define FORMS        (2 * BN6_FORM_CROSS_BEAST)
#define RIVAL_FORM   (FORMS + 1)   /* what the rival is asked about as: no form of BN6's */

static struct { uint32_t at; uint8_t len, was[32]; } changes[CHANGES_MOST];
static int nchanges, nbase, ninstall;   /* (the first `nbase` for good, to `ninstall` the run's character's, the rest the places' they stand in) */
static struct { bool in, sword, armed, combo; uint8_t charged, chips, rate; int slash; uint8_t face; CrossmodReach reach; uint32_t sprite; } own[RIVAL + 1];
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

/* whether `object` is a character of the player's who fights by himself: side 1's first (rival_field.h), or beside MegaMan (buddy_field.h) */
static bool rival(uint32_t object) {
	return own[RIVAL].in && object && (kit_has_beside() ? kit_is_beside(object) : hook_read32(BN6_BATTLE_PLAYERS + BN6_BATTLE_PLAYER_STEP) == object);
}

/* the one whose form `f` is, -1 none; and whose Cross's alone */
static int whose(uint32_t f) { return f < FORMS ? on[f] - 1 : f == RIVAL_FORM ? RIVAL : -1; }
static int whose_cross(uint32_t f) { return f < BN6_FORM_CROSS_BEAST || f == RIVAL_FORM ? whose(f) : -1; }

/* whose MegaMan's plain self `object` is, in no form: a rival, the run's character, -1 BN6's or a buddy */
static int plain(uint32_t object) { return rival(object) ? RIVAL : on[0] && !mate(object) ? HERO : -1; }

/* the form of the side `object` is on; a buddy's past them all, for he wears none and is not the run's character */
static uint32_t form_of(uint32_t object) {
	if (mate(object)) return FORMS;
	if (rival(object)) return RIVAL_FORM;
	return hook_read8(BN6_BATTLE_NAVI + (hook_read8(object + BN6_T1_ALLIANCE) & 1u) * BN6_BATTLE_NAVI_SIZE + BN6_NAVI_FORM);
}

/* the one MegaMan is as form `f`, in a Cross in his own body too, -1 himself */
static int body_of(uint32_t f) { return f < BN6_FORM_CROSS_BEAST && tinted[f] && !on[f] ? HERO : whose_cross(f); }

/* MegaMan's afterimage, as he steps up to a foe: in the body of who casts it, 0 BN6's own */
static uint32_t ghost_of(const HookRegs *r) {
	if (hook_read32(r->sp + 8) != (BN6_GHOST_LOADED | 1)) return 0;
	const uint32_t he = hook_read32(hook_read32(r->sp + 4) + BN6_GHOST_OF);
	if (mate(he) || rival(he)) return MATE_AT;
	const int k = form_of(he) ? body_of(form_of(he)) : plain(he);
	return k >= 0 && own[k].in ? own[k].sprite : 0;
}

/* (r2 the list's offset, r3 the sprite's by its number, r4 the list) */
static HookAct sprite_of(HookRegs *r, void *user) {
	(void)user;
	uint32_t k = r->r[3] / 4 - SPRITE, wave = wave_sprite_of(r);
	if (!r->r[2] && (mate(hook_read32(r->sp + 4)) || rival(hook_read32(r->sp + 4)))) wave = MATE_AT;
	if (!wave) wave = kit_sprite_of(r);
	if (!wave && !r->r[2] && !r->r[3]) wave = ghost_of(r);
	if (!wave && (r->r[2] || k > RIVAL || !own[k].in)) return HOOK_CONTINUE;
	r->r[0] = wave ? wave : own[k].sprite;
	r->r[12] = BN6_SPRITE_WORD_NEXT | 1;
	return HOOK_JUMP;
}

/* (r1 the sprite's number: where its arm is, his own. By a name, BN6_ARM_POINTS, MegaMan's is 0 whatever he wears, r5 his side) */
static HookAct arm_row(HookRegs *r, void *user) {
	(void)user;
	uint32_t k = r->r[1] - SPRITE;
	if (!r->r[1] && r->r[5] == 1 && own[RIVAL].in && !kit_has_beside()) k = RIVAL;
	else if (!r->r[1] && r->r[5] < 2) k = (uint32_t)body_of(hook_read8(BN6_BATTLE_NAVI + r->r[5] * BN6_BATTLE_NAVI_SIZE + BN6_NAVI_FORM));
	if (k > RIVAL) return HOOK_CONTINUE;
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
	if (k < 0 || k >= HERO) return HOOK_CONTINUE;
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
	if (own[k].chips == BN6_POWER_UNUSED6) {
		r->r[12] = (hold_charges(k, r->r[0], hook_read32(r->sp)) ? BN6_CHARGE_YES : BN6_CHARGE_NO) | 1;
		return HOOK_JUMP;
	}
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
 * and it goes before his face; his who fights by himself is not shown, drawn under the screen: what he holds is his own affair) */
static HookAct own_icon(HookRegs *r, void *user) {
	(void)user;
	const uint32_t he = hook_read32(r->r[4] + BN6_CHIP_ICON_OF);
	if (own[RIVAL].in && (hook_read8(he + BN6_T1_ALLIANCE) || rival(he))) { r->r[1] = ICON_UNSEEN; return HOOK_CONTINUE; }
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
 * run's character's, or a rival's) */
static HookAct plain_charged(HookRegs *r, void *user) {
	(void)user;
	const int k = plain(r->r[5]);
	if (k >= 0 && own[k].charged) hook_write8(r->r[4] + 7, own[k].charged);
	return HOOK_CONTINUE;
}

static HookAct plain_chips(HookRegs *r, void *user) {
	(void)user;
	const int k = plain(r->r[5]);
	if (k >= 0 && own[k].chips) r->r[0] = own[k].chips;
	return HOOK_CONTINUE;
}

/* (... and B and Left's, r0: his own shield or special for any other, as the one a hack gives MegaMan; BN6's AntiDmg stays) */
static HookAct plain_left(HookRegs *r, void *user) {
	(void)user;
	const int k = plain(r->r[5]);
	if (k >= 0 && r->r[0] != BN6_POWER_ANTIDMG && kit_left(k)) r->r[0] = kit_left(k);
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

static void chips_put(void) {
	uint8_t code[CHIPS_SIZE];
	chips_code(code, CHIPS_AT);
	emu_write(CHIPS_AT, code, sizeof code);
	if (!emu_hook(CHIPS_AT + CHIPS_POP, chips_set, NULL)) fprintf(stderr, "crossmod: a held sword's hook found no place\n");
	power_put(BN6_POWER_UNUSED, CHIPS_AT, BN6_CROSSMOD_CHIPS_HELD, 0);
}

/* BN4's Bubbler is there to play: its chips' spread shot, the first of their families */
static bool bubbler(void) {
	return emu_read32(BN6_ATTACK_FAMILIES_REF) == XATTACK_TABLE && emu_read32(xattack_entry(XATTACK_BN4)) != (XATTACK_STUB | 1);
}

static void bubble_put(void) {
	uint8_t code[BUBBLE_SIZE];
	bubble_code(code, BUBBLE_AT);
	emu_write(BUBBLE_AT, code, sizeof code);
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

/* BN6's own of each charged attack or the `k`-th's own, 0 his form's */
static uint8_t power_of(int k, CrossmodCharged c) {
	static const uint8_t powers[] = { [CROSSMOD_SLASH] = BN6_POWER_SLASH, [CROSSMOD_SHOOTING] = BN6_POWER_BASS_GOLD, [CROSSMOD_ROLLING] = BN6_POWER_BASS_SILVER,
		[CROSSMOD_BUBBLER] = BN6_POWER_UNUSED2, [CROSSMOD_WAVE] = BN6_POWER_UNUSED4 };
	if (c == CROSSMOD_BUBBLER && !bubbler()) return 0;
	return crossmod_strike(c) ? kit_strikes(k) ? BN6_POWER_UNUSED5 : 0 : powers[c];
}

/* what he does and what hurts him: form `as`'s, but for what his kind gives, and in his Cross (`moves`) his own charges */
static void rules(uint32_t f, uint32_t as, int k, bool moves) {
	uint8_t loadout[BN6_FORM_LOADOUT_SIZE];
	for (uint32_t i = 0; i < sizeof loadout; ++i) loadout[i] = emu_read8(BN6_FORM_LOADOUTS + BN6_FORM_LOADOUT_SIZE * as + i);
	if (moves && own[k].charged) loadout[BN6_LOADOUT_CHARGED] = own[k].charged;
	if (moves && own[k].chips) loadout[BN6_LOADOUT_CHIPS] = loadout[BN6_LOADOUT_CHIPS_NULL] = own[k].chips;
	if (moves && kit_left(k)) loadout[BN6_LOADOUT_LEFT] = kit_left(k);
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
	static bool chips, rolls, bubbles, strikes, holds;
	static int waves;   /* (0 not tried, 1 in, -1 cannot be) */
	if (own[k].chips == BN6_POWER_UNUSED && !chips) { chips_put(); chips = true; }
	if (own[k].chips == BN6_POWER_UNUSED3 && !rolls) { roll_put(); rolls = true; }
	if (own[k].chips == BN6_POWER_UNUSED6 && !holds) { power_put(BN6_POWER_UNUSED6, KIT_AT + KIT_HOLD, 60, 0); holds = true; }
	if (own[k].charged == BN6_POWER_UNUSED2 && !bubbles) { bubble_put(); bubbles = true; }
	if (own[k].charged == BN6_POWER_UNUSED5 && !strikes) { power_put(BN6_POWER_UNUSED5, KIT_AT + KIT_POWER, 90, 5); strikes = true; }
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

/* (crossmod_kit.h's hooks: once one has a move of his own, or somebody fights by himself) */
static bool kit_ready(void) {
	static int there;   /* (0 not tried, 1 in, -1 cannot be) */
	if (there) return there > 0;
	claims_begin(CROSSMOD_CLAIMS);
	there = kit_install(KIT_AT, fights_as, drawn_as) ? 1 : -1;
	return claims_end(), there > 0;
}

/* his own moves, his sparks and what he throws from `at` on, where they can be (kit_put) */
static uint32_t moves_put(int k, const CrossmodPut *put, uint32_t at, uint32_t most) { return kit_ready() ? kit_put(k, put, at, most) : at; }

/* what the hooks and the tables are to know of the k-th, his sprite at `at`; his charges' own code with him */
static void known(int k, const CrossmodPut *put, uint32_t at) {
	emu_write(at, put->sprite->data, put->sprite->size);
	own[k].in = true;
	own[k].sword = put->kind == CROSSMOD_SWORD;
	own[k].charged = power_of(k, put->charged);
	own[k].rate = put->rate;
	own[k].combo = put->chips == CROSSMOD_HELD_COMBO && kit_combo(k);
	own[k].chips = put->chips == CROSSMOD_HELD_CHIPS || own[k].combo ? BN6_POWER_UNUSED : put->chips == CROSSMOD_HELD_ROLLING ? BN6_POWER_UNUSED3 : put->chips == CROSSMOD_HELD_ELEMENT && kit_of(k) ? BN6_POWER_UNUSED6 : 0;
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
	const uint32_t end = moves_put(k, put, past, left);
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

/* him where MegaMan is outside a battle: on the field, in a chat box, in STATUS, by name in BN6's lines */
static void dives(const CrossmodSprite *field, const CrossmodSprite *mug, const uint8_t *called, int n) {
	uint8_t name[0x10];   /* (a line's end after it, were the way back ever lost) */
	for (uint32_t w = 0; w < BN6_LOOK_STATUS_WORDS; ++w) change32(BN6_LOOK_STATUS_WORD + 4 * w, HERO_BATTLE_AT);
	sprite_in(BN6_LOOK_FIELD_WORD, HERO_AT, field, CROSSMOD_HERO_FIELD);
	sprite_in(BN6_LOOK_MUGSHOT_WORD, HERO_MUG_AT, mug, CROSSMOD_HERO_MUG);
	memcpy(memset(name, 0xE6, sizeof name), called, (size_t)n);
	emu_write(HERO_NAME_AT, name, sizeof name);
	letters = (uint32_t)n;
}

bool crossmod_hero(const CrossmodHero *h) {
	const uint32_t field = emu_read32(BN6_LOOK_FIELD_WORD), mug = emu_read32(BN6_LOOK_MUGSHOT_WORD);
	hero_out();
	if (!h || h->put.sprite->size > CROSSMOD_HERO_BATTLE || !ready()) return false;
	moves_put(HERO, &h->put, HERO_EFFECTS_AT, CROSSMOD_EFFECTS);
	known(HERO, &h->put, HERO_BATTLE_AT);
	faces_grow();
	nbase = nchanges;
	on[0] = HERO + 1;
	byte_put(BN6_FORM_SPRITES, 0, SPRITE + HERO);
	as_form(BN6_FORM_OVERLAYS, 0, BN6_FORM_BEAST);
	as_form(BN6_FORM_OVERLAYS_END, 0, BN6_FORM_BEAST);
	hero_faces(h);
	hero_crosses(h->put.sprite);
	dives(h->battle ? NULL : h->field, h->battle ? NULL : h->mug, h->name, h->letters);
	if (h->battle) change32(BN6_LOOK_FIELD_WORD, field), change32(BN6_LOOK_MUGSHOT_WORD, mug);
	ninstall = nchanges;
	return true;
}

uint32_t crossmod_body_at(void) { return HERO_BATTLE_AT; }
uint32_t crossmod_mate_at(void) { return MATE_AT; }

bool crossmod_mate(const CrossmodSprite *s, bool (*is_him)(uint32_t object)) {
	is_mate = NULL;
	if (!s || s->size > CROSSMOD_MATE_ROOM || !ready()) return false;
	emu_write(MATE_AT, s->data, s->size);
	(void)kit_ready();
	is_mate = is_him;
	return true;
}

#define RIVAL_NAME_AT (MATE_AT + CROSSMOD_MATE_ROOM - 0x10u)   /* (the last of the room, a rival's alone) */

uint32_t crossmod_rival_name(const uint8_t *name, int n) {
	uint8_t entry[0x10];
	_Static_assert(2 + CROSSMOD_RIVAL_CALLED < sizeof entry, "a rival's name past its room");
	memset(entry, 0xE6, sizeof entry), put16(entry, 2);
	memcpy(entry + 2, name, (size_t)(n > CROSSMOD_RIVAL_CALLED ? CROSSMOD_RIVAL_CALLED : n));
	emu_write(RIVAL_NAME_AT, entry, sizeof entry);
	return RIVAL_NAME_AT;
}

bool crossmod_rival(const CrossmodPut *put) {
	own[RIVAL].in = false;
	kit_known(RIVAL, NULL);
	kit_beside(NULL);
	if (!put || put->sprite->size > RIVAL_NAME_AT - MATE_AT || !ready()) return false;
	const uint32_t past = MATE_AT + (((uint32_t)put->sprite->size + 15u) & ~15u), end = RIVAL_NAME_AT;
	moves_put(RIVAL, put, past, end > past ? end - past : 0);
	/* (the code of a charge none had yet stays in: what it changes goes under the run's character's, who is given back before it) */
	const int from = nchanges;
	known(RIVAL, put, MATE_AT);
	for (int i = from; i < nchanges; ++i, ++ninstall) {
		const __typeof__(changes[0]) c = changes[i];
		memmove(&changes[nbase + 1], &changes[nbase], sizeof c * (size_t)(i - nbase));
		changes[nbase++] = c;
	}
	return true;
}

bool crossmod_rival_shields(void) { return own[RIVAL].in && kit_shields(RIVAL); }
bool crossmod_rival_combo(void) { return own[RIVAL].in && kit_combo(RIVAL); }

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
	if (b->dives) dives(&b->field, b->mug.data ? &b->mug : NULL, b->name, b->letters);
	else change32(BN6_LOOK_FIELD_WORD, field), change32(BN6_LOOK_MUGSHOT_WORD, mug);
	ninstall = nchanges;
	return true;
}

void crossmod_hero_gone(void) {
	crossmod_hero(NULL);
	uint32_t from = emu_read32(BN6_LOOK_FIELD_WORD) - BUS;
	if (CROSSMOD_ROOM && from < ROM_SIZE) emu_write(HERO_AT, R.data + from, ROM_SIZE - from < CROSSMOD_HERO_FIELD ? ROM_SIZE - from : CROSSMOD_HERO_FIELD);
}
