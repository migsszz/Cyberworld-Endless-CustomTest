/* Where a custom Cross (crossmod_install.h) takes a Cross's place in BN6's
 * battles, past the tables by form of bn6_forms.h. All of it the same code
 * at the same place in Gregar (USA) and its two hacks, and checked before
 * a hook goes in (BN6_CROSSMOD_CODE); docs/rom/custom-crosses.md has how
 * each was found. */
#ifndef CW_BN6_CROSSMOD_H
#define CW_BN6_CROSSMOD_H

#define BN6_SPRITE_WORD       0x0800270Eu /* ldr r0,[r4,r3] in sprite_load (0x080026E4): a sprite's address by its list (r2 its offset, r4 it) and number */
#define BN6_GHOST_LOADED      0x080E463Cu /* past the load of an afterimage's sprite (the fourth kind's 0x28, its first parameter 0xFF: 0x080E4632) by the Navi's
                                           * number alone, MegaMan's his own, whose it is at +0x4C */
#define BN6_GHOST_OF          0x4C
#define BN6_SPRITE_WORD_NEXT  0x08002710u /* ... (r3, four times it), on to the test of its bit 31 */
#define BN6_ARM_ROW_READ      0x0801888Cu /* ldrb r1,[r2,r1]: the arm's row by list 0's number (r1), */
#define BN6_ARM_ROW_DONE      0x08018898u /* ... its way back, r0 the record */
#define BN6_CHIP_ICON_PUT     0x0801C100u /* movs r2,#0xff as the icon of a Navi's next chip is drawn (0x0801C082, six of eight bytes at 0x020352E0, r4 one:
                                           * +1 and +2 where it stands from him by his arm's point BN6_ARM_POINT_ICON, +4 he): r0 its left and r1 its top on the screen, */
#define BN6_CHIP_ICON_OF      4
#define BN6_GAUGE_BOTTOM      16          /* ... and where the Custom gauge, drawn over it, ends */
#define BN6_ARM_EFFECT_SET    0x080BA60Cu /* movs r0,#4 as what goes with an arm is set up (the fourth kind's 5, 0x080BA6A0 spawns it, r5 it: +4 its row
                                           * at 0x080BA444, five bytes, the last the arm's point it stands on, 0 none; +0x4C whose it is), where it
                                           * stands from him just set, in sixteenths of sixteen bits: */
#define BN6_ARM_EFFECT_X      0x40        /* ... across, */
#define BN6_ARM_EFFECT_UP     0x48        /* ... and up, added each frame (0x080BA616) */
#define BN6_ARM_EFFECT_OF     0x4C
#define BN6_ARM_EFFECT_BLADE  3           /* a row: the swords' blade, drawn over MegaMan's pictures with no point of its own */
#define BN6_ARM_EFFECT_BLADES 0x19        /* ... and four more from here */
#define BN6_CHIP_BONUS_BY_FORM 0x0800EF5Cu /* movs r1,#0x2c: a chip's (r4) bonus by the form of who uses it (r5), before the form is read; its end BN6_CHIP_BONUS_DONE */
#define BN6_CROSS_SUMMON_AT   0x08014BB2u /* ldrb r0,[r5,#0x12] as the Cross's Navi is about to be summoned behind MegaMan, r4 the form, */
#define BN6_CROSS_SUMMON_NEXT 0x08014BBCu /* ... past the summon */
#define BN6_SWING_BEGUN       0x080EF7B4u /* movs r0,#1 in the swords' family (0x41: 0x080EF746), the swing's animation just set; r7 the attack (+3 its kind) */
#define BN6_FACE_END_SENT     0x0801CBDEu /* ldr r1,=0x06017680 as the emotion window's right end is sent, r0 it (0x0872B850, 0x80 bytes, one for every face), r4 the face */
#define BN6_FACE_BY_MOOD      0x0801E6BAu /* adds r1,r3,#0 where no form is on (0x0801E6A8): r0 MegaMan's face by his mood (0x0801E6F4, 0-4), r1 the form, 0 */
#define BN6_CHAT_LETTER       0x0803FF2Cu /* ldrb r1,[r4]: a chat box's next letter or command, r4 where it is read (from and back to r5's +0x2C), */
#define BN6_CHAT_LETTER_TWIN  0x08040044u /* ... and the same of the reader's twin */
#define BN6_NOTE_LETTER       0x08046162u /* ldrb r1,[r0]: the same of a text drawn whole, a chip's description, r0 where it is read */
#define BN6_ARM_FLASH         0x080EC8D8u /* movs r1,#0x2c: MegaMan's arm flash, before his form is read (BN6_ARM_FLASH_FORM): a Cross's has its arm in it, */
#define BN6_ARM_FLASH_NONE    0x080EC916u /* ... and plain MegaMan's too: its way out with none (r7 his AI data, its +0x68 the object) */
#define BN6_CHIP_RECORDS_REF  0x08021AB0u /* the chips' records, named by the routine that finds one (0x08021AA4) */
#define BN6_ELEMENT_SWORD     5           /* a chip record's +6 */
#define BN6_ELEMENT_NULL      0x0A

#define BN6_CROSSMOD_DUST     10          /* DustCross's form: the Custom screen has a button by it, */
#define BN6_CROSSMOD_BUTTON   0x08027F18u /* ... cmp r7,#0xa as it sets up (BN6_DUST_ELEMENTS, r7 the form), */
#define BN6_CROSSMOD_NO_BUTTON 0x08027F38u /* ... on where the form is another */
#define BN6_LOADOUT_CHARGED   3           /* BN6_FORM_LOADOUTS: the charged shot's power attack, */
/* In no form they are his NaviStats' instead (0x0800FEEC as a battle begins, and its twin 0x0800FF5E as they change,
 * BN6_PLAIN_TWIN on): */
#define BN6_PLAIN_CHARGED     0x0800FF20u /* movs r1,#0x39, his charged shot's power attack just kept at r4's (his AI data) +7 */
#define BN6_PLAIN_CHIPS       0x0800FF26u /* strb r0,[r4,#5]: a held chip's */
#define BN6_PLAIN_CHIPS_NULL  0x0800FF32u /* strb r0,[r4,#0x11]: ... a Null one's */
#define BN6_PLAIN_TWIN        0x72u
#define BN6_POWER_SLASH       0x12        /* ... SlashCross's wide slash (0x08011CD6: 60 and 20 more an Attack) */
#define BN6_LOADOUT_CHIPS     1           /* ... a held chip's, */
#define BN6_LOADOUT_CHIPS_NULL 5          /* ... and a Null one's (0x0800FB8C; 0x08013374) */
#define BN6_POWER_UNUSED      0x0E        /* ... an empty one no loadout names, in Gregar nor its hacks: a custom Cross's chips' */
#define BN6_POWER_UNUSED2     0x13        /* ... another: his Bubbler */
#define BN6_CROSSMOD_CHIPS_HELD 50        /* ... and its charge, in frames */
#define BN6_POWER_UNUSED3     0x38        /* ... an empty one again: a chip held for Hell's Rolling, */
#define BN6_CROSSMOD_ROLL_HELD 60         /* ... and its charge */
#define BN6_POWER_UNUSED5     0x2D        /* ... and an empty one: a mod's own charged attack (crossmod_blows.c), */
#define BN6_POWER_UNUSED6     0x2E        /* ... its twin no loadout names either: a chip held as his mod has it (crossmod_hold.c) */
#define BN6_POWER_UNUSED4     0x4D        /* ... a plain shot's twin (0x08011A26) no loadout names either: the poison wave */
#define BN6_POWER_ROLLING     0x0801263Au /* power attack BN6_POWER_BASS_SILVER's routine: 10 an Attack, family 0x38 */
#define BN6_CHARGE_TEST_ELEMENT 0x08013248u /* adds r7,r0,#0 in the chip charge's test (BN6_CHARGE_TEST), r0 the chip's record, r5 MegaMan; on to */
#define BN6_CHARGE_YES        0x08013366u /* ... its yes (BN6_CHARGE_NO its no) */
/* What the chips' routine calls (crossmod_install.c chips_code) */
#define BN6_CHIP_USE          0x080127C0u /* the hand's chip used (r0 whether charged): its attack's numbers, its family */
#define BN6_CHIP_RECORD_OF    0x08021AA4u /* r0 a chip: its record */
#define BN6_POWER_BY_ATTACK   0x08012642u /* r0 and r1 more an Attack (to 5) */
#define BN6_NAVI_STAT         0x08013774u /* r0 his NaviStats' byte r1 (1 his Attack, from 0), r5 he */
#define BN6_SHOT_STRENGTH     0x08011A9Eu /* movs r1,#0x4f in the charged shot's power attack (1: 0x08011A7E), its damage just set at r7's +8 */
#define BN6_FAMILY_CANNON     0x14        /* the cannons', kind 4 GigaCan's: a burst round what it hits */
#define BN6_CANNON_BURST      4
#define BN6_SWORD_TWICE       0x0B        /* BN6_FAMILY_SWORD's kind that swings a LifeSword twice */
/* BN6's ground wave, its Mettaur's, its wave chips' (92-94) and a custom Cross's poisoned (crossmod_attacks.c):
 * the third kind's 0x16 (0x080C83B0; spawned by 0x080C8554, r4 its parameters, the next panel's with the same), by a row of
 * four a kind at 0x080C8370: its sprite in list 4, its animation, the frames to the next, what it makes of a panel */
#define BN6_T3_WAVE           0x16
#define BN6_WAVE_SPRITE       3
#define BN6_CUBES_SPRITE      0           /* ... and its cubes' (the third kind's 0xA3: 0x080DB0E2), */
#define BN6_CUBES_ICE         2           /* ... the ice one's animation, in the second of its palettes */
#define BN6_WAVE_KIND         8           /* 11 frames a panel (0 22, 1 16, 3 6) */
#define BN6_WAVE_NO_PANEL     0xFF
#define BN6_FAMILY_WAVE       0x31        /* the wave chips' (0x080EE98C): a hand's swing, the wave on its third frame */
#define BN6_WAVE_PANEL        0x080C8436u /* ldrb r2,[r4,#3] as it comes up on a panel, r0 and r1 it, */
#define BN6_WAVE_PANEL_NEXT   0x080C8438u /* ... and the call that changes it */
#define BN6_WAVE_STRUCK       0x080C84A8u /* tst r0,r0 each frame, r0 what its collision data has struck (+0x70), r5 it */
#define BN6_PANEL_STEP_TYPE   0x0801A1A8u /* ldrb r0,[r0,#2] in BN6_PANEL_STEP, before BN6_PANEL_STEP_POISON; */
#define BN6_PANEL_STEP_DONE   0x0801A1FAu /* ... its way out */
#define BN6_WAVE_CODE { { BN6_WAVE_PANEL, 0x78E2 }, { BN6_WAVE_STRUCK, 0x4200 }, { BN6_PANEL_STEP_TYPE, 0x7880 }, { BN6_PANEL_STEP_DONE, 0xBD80 }, \
	{ BN6_POWER_ROLLING, 0xB500 }, { 0x080C8554u, 0xB500 }, { 0x080EE98Cu, 0xB500 } }
/* A custom Cross's own moves (crossmod_kit.c). Of BN6's routines, r5 he: */
#define KIT_FAMILY            0xCF        /* ... the combo's and the shield's attack family, the last of the Souls' range (xattack_grow.h), none of theirs */
#define KIT_BEGIN             2           /* ... its first hook, past its push */
#define KIT_SPARKS            0xF0u       /* the first's number among BN6's glows, past them all */
#define BN6_ANIM_SET          0x0800F2B6u /* his animation r0, from its start */
#define BN6_ATTACK_STANDS     0x08011450u /* ... what the swords' family calls as one begins, */
#define BN6_ATTACK_LOCKED     0x0800FDB6u /* ... and after it (BN6_COUNTER_WINDOW) */
#define BN6_SOUND             0x080005CCu /* (BN6_PLAY_SOUND) */
#define BN6_FLAG_SET          0x0801A152u /* r0 ORed into his BN6_COLL_FLAGS, */
#define BN6_FLAG_CLEAR        0x0801A15Cu /* ... and out of them: */
#define BN6_FLAG_GUARD        0x00000001u /* ... as BN6's Shield has him while it is up (0x080EE4BE), */
#define BN6_FLAG_ACTING       0x00400000u /* ... and as every attack does to its end */
#define BN6_SWORD_HIT         0x080D9A92u /* a sword's hit, the third kind's 0x96: r0 and r1 the panel before him, r2 its element, r4 its parameters (its
                                           * kind, a row of 16 at 0x080D97BC: 0 that panel, 1 its column, 2 it and the one behind, 0x10 SlashCross's), r6 its damage */
#define BN6_SWORD_ELEMENT     0x80
#define BN6_SWORD_LEAVES      0x080D99A6u /* ldrb r3,[r7,#2] as it is set up (r5 it): what it leaves, on to */
#define BN6_SWORD_LEAVES_NEXT 0x080D99A8u
#define BN6_SWORD_REACHES     0x080D99B2u /* ldrb r0,[r7,#3] as it is set up: its region (BN6_COLL_REGION), on to */
#define BN6_SWORD_REACHES_NEXT 0x080D99B4u
#define BN6_SWORD_MOVES       0x080D9A2Au /* ldrb r0,[r5,#0x12] where it struck nothing yet and flies on; */
#define BN6_SWORD_MOVED       0x080D9A78u /* ... past that, */
#define BN6_SWORD_ENDS        0x080D9A68u /* ... and its end */
#define BN6_REGION_WIDE_LONG  20          /* ... its panel, the two beside it and the next down the row (the lists' table 0x08019B78) */
#define BN6_REGION_LIFESWORD  17          /* ... its panel and the next, three rows wide */
#define BN6_OBJECT_SHOWN      0x02u       /* ... and in its first byte whether it is drawn */
#define BN6_SWORD_BLINKS      0x080D9A0Au /* ldrb r0,[r5] as a hit that struck is shown again every other frame, on to */
#define BN6_SWORD_BLINKED     0x080D9A78u
#define BN6_LEAVES_FLINCH     1           /* ... a flinch alone (2 a flash, 3 both, a row's own) */
#define BN6_WAVE_SPAWN        0x080C8554u /* the wave: r0 and r1 its panel, r2 its element, r4 its parameters, r6 its damage */
#define BN6_WAVE_KIND_FAST    0x0F        /* ... a row with no panel's change, as BN6_WAVE_KIND, */
#define BN6_WAVE_FAST         6           /* ... and as many frames a panel */
#define BN6_WAVE_X            0x34        /* where it is drawn across, in sixteen bits of a pixel */
#define BN6_WAVE_LEFT         0x20        /* u16 its frames to the next, */
#define BN6_WAVE_LINGERS      0x22        /* ... and after it */
#define BN6_WAVE_HIDDEN       0xF0        /* ... its whole pixels as BN6 puts one away (0x080C8546), */
#define BN6_WAVE_GONE         8           /* ... and its state then */
#define BN6_WAVE_STANDS       0x080C83E8u /* tst r0,r3 as it comes up: r0 its panel's flags, r3 a hole's none, */
#define BN6_WAVE_STOOD        0x080C84A0u /* ... and each frame */
#define BN6_WAVE_RUMBLES      0x080C846Eu /* movs r0,#0xa6, its sound, to */
#define BN6_WAVE_RUMBLED      0x080C8474u
#define BN6_WAVE_COUNTS       0x080C84DCu /* ldrb r0,[r5,#0xa] each frame till it sends the next */
#define BN6_WAVE_SENDS        0x080C8508u /* movs r3,#0 as it does, r0 and r1 the next's panel, to */
#define BN6_WAVE_SENT         0x080C8512u
#define BN6_LEFT_POWER        0x08011798u /* ldrb r0,[r6,#8]: B and Left's power attack (BN6_AI_POWER_C) about to be set up, r7 its attack's variables, */
#define BN6_LEFT_POWER_SET    0x080117A2u /* ... its way out, r0 the family */
#define BN6_POWER_SHIELD      0x3B        /* ... BN6's own Shield (0x0801216E) */
#define BN6_POWER_REFLECT     0x3C        /* ... its Reflect (0x08012194) */
#define BN6_POWER_ANTIDMG     0x3D        /* ... and its AntiDmg (0x080121BC), what each sets his attack's variables to: */
#define BN6_REFLECT_FAMILY    0x2B        /* ... its family, and at +3 its kind, at +0xC its look, */
#define BN6_REFLECT_KIND      4
#define BN6_REFLECT_LOOK      0x114u
#define BN6_REFLECT_LOCK      0x28        /* ... and at +5 the frames till B and back does it again */
#define BN6_ANTIDMG_FAMILY    0x5A        /* ... and the other's, for so many frames at +0x10 */
#define BN6_ANTIDMG_FOR       0x1E
#define BN6_ANTIDMG_LOCK      0x46
#define BN6_HELD_SET          0x0800FBCCu /* pop {r0}: a held chip's power attack set, its family r0, r7 his attack's variables: */
#define BN6_LOCK_PANEL        0x080E298Au /* ldr r1,[r5,#0x58]: r0, r1 the column and row of Beast Out's lock, which a step up is to (0x080EC1D2), */
#define BN6_LOCK_HELD         0x080E2994u /* ... and the lock held still for it, */
#define BN6_LOCK_LET_GO       0x080E29A2u /* ... and let go: none of the three where no lock is, its object */
#define BN6_AI_LOCK           0x40        /* ... by his AI data, 0 out of Beast Out */
#define BN6_HELD_STEPS        0x1D        /* ... 1 and he steps up to the foe for it, as SlashCross's Beast Out does */
#define BN6_KEYS_NEW          0x08012E2Au /* ldrh r2,[r4,#0x22] in BN6_KEY_COPY, every iteration: r3 a side's new keys, r4 his AI data, r7 the side */
#define BN6_LEFT_ASKED        0x08013136u /* ldrb r0,[r4,#0x15] where he could act: whether B and then, within 8 frames, the one back ask for it (r4 his AI data); on to */
#define BN6_SHOT_ASKED        0x080131D8u /* ... past that and past B's shot (0x08013176), which B let go in the same iteration would ask for and get first */
#define BN6_LEFT_REQUEST      0x10u       /* BN6_AI_FLAGS: B and the one back's move */
#define BN6_PLAIN_LEFT        0x0800FF2Eu /* strb r0,[r4,#8]: the same of plain MegaMan's, from his NaviStats, 0xFF none (BN6_PLAIN_TWIN) */
#define BN6_LOADOUT_LEFT      4           /* ... and a form's */
#define BN6_SHOT_HELD         0x080EC7A2u /* movs r0,#1 in the buster's family (0x11), his arm just out, */
#define BN6_SHOT_HELD_CHARGED 0x080ED1A6u /* ... and movs r0,#4 in the charged shot's (0x16) */
#define BN6_SHOT_FLASHES      0x080EC826u /* push {r7}: the flash at the buster's mouth, */
#define BN6_SHOT_FLASHED      0x080EC832u
#define BN6_SHOT_FLASHES_CHARGED 0x080ED1D0u
#define BN6_SHOT_FLASHED_CHARGED 0x080ED1E2u
#define BN6_SPRITES_GLOW      5           /* the sprite list of the glow round one who charges (the fourth kind's 8): */
#define BN6_GLOW_SPRITE       8           /* ... a B charge's, its animations by BN6_AI_CHARGE, */
#define BN6_GLOW_SPRITE_CHIP  0x15        /* ... and a held chip's */
#define BN6_GLOW_PICKED       0x080E2274u /* ldr r3,[r5,#0x6c]: r2 which, before it is loaded where it is not yet (BN6_GLOW_PICK_NEXT) */
#define BN6_GLOW_STAGE        0x080E2206u /* strb r0,[r5,#0x10]: its animation, BN6_AI_CHARGE, r4 he: whether it shows, its sounds and place after it, */
#define BN6_GLOW_DONE         0x080E223Cu /* ... and its end */
#define BN6_STRUCK_BROKEN     2u          /* in BN6_COLL_HITS_WORD: what struck him broke his guard */
#define BN6_KEY_B             0x02u       /* (the pad's) */
#define BN6_KEY_LEFT          0x20u
#define BN6_KEY_RIGHT         0x10u
#define BN6_KEY_PAD           0xF0u       /* ... any way of it */
#define BN6_FIELD_COLUMNS_LAST 6
#define BN6_KIT_CODE { { BN6_ANIM_SET, 0xB500 }, { BN6_ATTACK_STANDS, 0xB500 }, { BN6_ATTACK_LOCKED, 0xB500 }, { BN6_FLAG_SET, 0x6D69 }, { BN6_FLAG_CLEAR, 0x6D69 }, \
	{ BN6_SWORD_HIT, 0xB500 }, { BN6_SWORD_LEAVES, 0x78BB }, { BN6_SWORD_BLINKS, 0x7828 }, { BN6_SWORD_REACHES, 0x78F8 }, { BN6_SWORD_MOVES, 0x7CA8 }, { BN6_KEYS_NEW, 0x8C62 }, { BN6_LEFT_ASKED, 0x7D60 }, { BN6_SHOT_ASKED, 0xF01A }, { BN6_WAVE_SPAWN, 0xB500 }, { BN6_WAVE_STANDS, 0x4218 }, { BN6_WAVE_STOOD, 0x4218 }, \
	{ BN6_WAVE_RUMBLES, 0x20A6 }, { BN6_WAVE_COUNTS, 0x7AA8 }, { BN6_WAVE_SENDS, 0x2300 }, { BN6_LEFT_POWER, 0x7A30 }, { BN6_LEFT_POWER_SET, 0xBDC0 }, \
	{ BN6_FLAME_SPAWN, 0xB500 }, { BN6_CHARGE_READ, 0x5A50 }, { BN6_CHARGE_WAS_READ, 0xBD90 }, \
	{ BN6_SHOT_HELD, 0x2001 }, { BN6_SHOT_HELD_CHARGED, 0x2004 }, { BN6_SHOT_FLASHES, 0xB480 }, { BN6_SHOT_FLASHES_CHARGED, 0xB480 }, { BN6_GLOW_PICKED, 0x6EEB }, { BN6_GLOW_STAGE, 0x7428 }, { BN6_GLOW_DONE, 0xBDD0 } }
/* A mod's own charged attack (crossmod_blows.c): BN6's flame (HeatCross's, its family 0x27 at 0x080EE0A4: r0 and r1 its panel, r2 its
 * element, r3 its height, r4 its frames and, in the second byte, how many more panels it goes on to, r6 its damage, r7 0), and, r5 he, his panel
 * kept for him while he is off it (r0 and r1 it) and given back, where he is drawn from his panel, his collision data's panel from his,
 * its region on again (r0 1); his charge time about to be read (r1 ten times the power attack's id and twice his Charge, r5 he), and past it */
#define BN6_FLAME_SPAWN       0x080C6DE8u
#define BN6_PANEL_KEPT        0x0801BB1Cu
#define BN6_PANEL_GIVEN_BACK  0x0801BB46u
#define BN6_PLACE_BY_PANEL    0x0800E29Cu
#define BN6_COLL_PANELS       0x0801A04Cu
#define BN6_COLL_REGION_BACK  0x0801A07Cu
#define BN6_CHARGE_READ       0x08012FA8u
#define BN6_CHARGE_WAS_READ   0x08012FAAu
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
#define BN6_CROSSMOD_CODE { { BN6_CHAT_LETTER, 0x7821 }, { BN6_CHAT_LETTER_TWIN, 0x7821 }, { BN6_NOTE_LETTER, 0x7801 }, { BN6_SPRITE_WORD, 0x58E0 }, { BN6_ARM_ROW_READ, 0x5C51 }, { BN6_ARM_ROW_DONE, 0x46F7 }, { BN6_ARM_EFFECT_SET, 0x2004 }, { BN6_CHIP_ICON_PUT, 0x22FF }, { BN6_CHIP_BONUS_BY_FORM, 0x212C }, { BN6_CROSS_SUMMON_AT, 0x7CA8 }, \
	{ BN6_SWING_BEGUN, 0x2001 }, { BN6_ARM_FLASH, 0x212C }, { BN6_FACE_END_SENT, 0x4962 }, { BN6_FACE_BY_MOOD, 0x1C19 }, { BN6_CHARGE_TEST_ELEMENT, 0x1C07 }, { BN6_PLAIN_CHARGED, 0x2139 }, { BN6_PLAIN_CHIPS, 0x7160 }, { BN6_PLAIN_CHIPS_NULL, 0x7460 },\
	{ BN6_PLAIN_LEFT, 0x7220 }, { BN6_PLAIN_LEFT + BN6_PLAIN_TWIN, 0x7220 }, { BN6_PLAIN_CHARGED + BN6_PLAIN_TWIN, 0x2139 }, { BN6_PLAIN_CHIPS + BN6_PLAIN_TWIN, 0x7160 }, { BN6_PLAIN_CHIPS_NULL + BN6_PLAIN_TWIN, 0x7460 }, \
	{ BN6_NAVI_STAT, 0xB540 }, { BN6_SHOT_STRENGTH, 0x214F }, { BN6_CHIP_USE, 0xB5D0 }, { BN6_CHIP_RECORD_OF, 0x4902 }, { BN6_POWER_BY_ATTACK, 0xB500 }, { BN6_CROSSMOD_BUTTON, 0x2F0A }, { 0x0801289Au, 0x2806 }, { 0x08012920u, 0x2807 }, { 0x08012B12u, 0x2807 }, { 0x08012B66u, 0x2806 }, \
	{ 0x08012C6Cu, 0x2804 }, { 0x08012C86u, 0x2802 }, { 0x08014B5Cu, 0x2809 }, { 0x0801ACD6u, 0x2807 }, { 0x080F1978u, 0x2805 }, \
	{ 0x0802A4D4u, 0x2905 }, { 0x080F0A90u, 0x1C01 }, { 0x080F0C10u, 0x1C01 } }

#endif
