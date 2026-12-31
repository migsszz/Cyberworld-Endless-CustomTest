/* Where a custom Cross (crossmod_install.h) takes a Cross's place in BN6's
 * battles, past the tables by form of bn6_forms.h. All of it the same code
 * at the same place in Gregar (USA) and its two hacks, and checked before
 * a hook goes in (BN6_CROSSMOD_CODE); docs/rom/custom-crosses.md has how
 * each was found. */
#ifndef CW_BN6_CROSSMOD_H
#define CW_BN6_CROSSMOD_H

#define BN6_SPRITE_WORD       0x0800270Eu /* ldr r0,[r4,r3] in sprite_load (0x080026E4): a sprite's address by its list (r2 its offset, r4 it) and number */
#define BN6_SPRITE_WORD_NEXT  0x08002710u /* ... (r3, four times it), on to the test of its bit 31 */
#define BN6_ARM_ROW_READ      0x0801888Cu /* ldrb r1,[r2,r1]: the arm's row by list 0's number (r1), */
#define BN6_ARM_ROW_NEXT      0x0801888Eu /* ... on with it */
#define BN6_CHIP_BONUS_BY_FORM 0x0800EF5Cu /* movs r1,#0x2c: a chip's (r4) bonus by the form of who uses it (r5), before the form is read; its end BN6_CHIP_BONUS_DONE */
#define BN6_CROSS_SUMMON_AT   0x08014BB2u /* ldrb r0,[r5,#0x12] as the Cross's Navi is about to be summoned behind MegaMan, r4 the form, */
#define BN6_CROSS_SUMMON_NEXT 0x08014BBCu /* ... past the summon */
#define BN6_SWING_BEGUN       0x080EF7B4u /* movs r0,#1 in the swords' family (0x41: 0x080EF746), the swing's animation just set; r7 the attack (+3 its kind) */
#define BN6_CHIP_RECORDS_REF  0x08021AB0u /* the chips' records, named by the routine that finds one (0x08021AA4) */
#define BN6_ELEMENT_SWORD     5           /* a chip record's +6 */

#define BN6_CROSSMOD_DUST     10          /* DustCross's form: the Custom screen has a button by it, */
#define BN6_CROSSMOD_BUTTON   0x08027F18u /* ... cmp r7,#0xa as it sets up (BN6_DUST_ELEMENTS, r7 the form), */
#define BN6_CROSSMOD_NO_BUTTON 0x08027F38u /* ... on where the form is another */
#define BN6_LOADOUT_CHARGED   3           /* BN6_FORM_LOADOUTS: the charged shot's power attack, */
#define BN6_POWER_SLASH       0x12        /* ... SlashCross's wide slash (0x08011CD6: 60 and 20 more an Attack) */
#define BN6_WEAK_BREAKER      0x10        /* BN6_FORM_WEAKNESSES: SlashCross's */

/* Where BN6 knows one of the ten by its number outside its tables, and by
 * which register: Aqua chips healing in SpoutCross and charging twice as
 * strong, TomahawkCross's Wood chips and its guard, EraseCross's fours,
 * ElecCross's lightning, GroundCross's drill put away, ChargeCross's chips
 * and its sixth; and SlashCross's, whose sword is swung at once */
#define BN6_CROSSMOD_SWORD    8           /* (a register's number with this: asked for SlashCross) */
#define BN6_CROSSMOD_POWERS { { 0x0801289Au, 0 }, { 0x08012920u, 0 }, { 0x08012B12u, 0 }, { 0x08012B66u, 0 }, { 0x08012C6Cu, 0 }, \
	{ 0x08012C86u, 0 }, { 0x08014B5Cu, 0 }, { 0x0801ACD6u, 0 }, { 0x080F1978u, 0 }, { 0x0802A4D4u, 1 }, \
	{ 0x080F0A90u, BN6_CROSSMOD_SWORD }, { 0x080F0C10u, BN6_CROSSMOD_SWORD } }
#define BN6_CROSSMOD_CODE { { BN6_SPRITE_WORD, 0x58E0 }, { BN6_ARM_ROW_READ, 0x5C51 }, { BN6_CHIP_BONUS_BY_FORM, 0x212C }, { BN6_CROSS_SUMMON_AT, 0x7CA8 }, \
	{ BN6_SWING_BEGUN, 0x2001 }, { BN6_CROSSMOD_BUTTON, 0x2F0A }, { 0x0801289Au, 0x2806 }, { 0x08012920u, 0x2807 }, { 0x08012B12u, 0x2807 }, { 0x08012B66u, 0x2806 }, \
	{ 0x08012C6Cu, 0x2804 }, { 0x08012C86u, 0x2802 }, { 0x08014B5Cu, 0x2809 }, { 0x0801ACD6u, 0x2807 }, { 0x080F1978u, 0x2805 }, \
	{ 0x0802A4D4u, 0x2905 }, { 0x080F0A90u, 0x1C01 }, { 0x080F0C10u, 0x1C01 } }

#endif
