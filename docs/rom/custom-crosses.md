---
type: ROM Map
title: "Custom Crosses and characters in BN6's engine"
description: "How a Hub OS character is made into a BN6 MegaMan sprite and stands on the form of one of the ROM's own Crosses that CROSSSELECT does not list (`src/emu/crossmod_install.c`): and how one takes MegaMan's own place for a run: the tables written, the hooks, what is put back, and the room past the cartridge."
tags: [rom, bn6, crosses, hooks, free-space]
generated: { by: claude-code/claude, at: 2026-12-31T21:00:00Z }
sources:
  - id: gregar
    resource: "Mega Man Battle Network 6: Cybeast Gregar (USA), BR5E, SHA-1 89fe0bac4fd3d2ab1d2ca35e87ef8b1294a84cd6"
    title: "The forms' tables and code, the same in SF Black Ace and SF Red Joker"
---

# Custom Crosses and characters in BN6's engine

[Custom Crosses](../game/meta/custom-crosses.md) says what they are to a
player. BN6 has no form number free for one: every table of forms is full.
But CROSSSELECT lists five Crosses at a time, and the ROM's own list has
five places, so with a custom Cross among the five one of those places is
always unlisted. He stands there while he is listed.

## His place

`crossmod_listed` is told the five each time they change. First every
place borrowed is put back byte for byte. Then each custom Cross among the
five takes the last of the places that is neither listed nor taken,
DustCross's form only when nothing else is free (its button is suppressed
there). In that place are written:

- his row and its two palettes, and the flag CROSSSELECT asks for it
  (`0x1471`, free otherwise and held only while he stands there);
- the form's rules (its element, charge, chip bonus), and those of its
  Beast Out from Gregar's plain one, or the hack's final form;
- the form's sprite number (`0xF0` on) and emotion window (`0x78` on, its
  worn out one five further).

`powers_cross_worn` turns a form number read from a battle back into his
own number (11 to 15). The run says which are held, not BN6's flags.

## His sprite

`src/core/crossmod_sprite.c` cuts each frame the animation file names into
the GBA's objects and writes BN6's sprite format, one palette, with the
animations of the ROM's MegaMan in their order. A state the character has
not falls back on a near one. All sprites, faces and their pointer tables
lie past the cartridge's end, in `CROSSMOD_ROOM` (1 MB) after the free
space the engine has; a build without that room has none.

The mods cut the shooting arm out of the body: a picture has a point named
"Buster" and the arm is a state of its own, `BUSTER`. BN6's MegaMan has his
buster in every picture he shoots in, and a weapon's goes over it, so the
mod's is drawn into his. BN6 then puts the arm of the Cross whose place he
has over that (the arm's flash by form, `0x080EC8D8`; the hacks' have none):
for him a hook takes the routine's way out with no object (`0x080EC916`).

The emotion window is a face of 32 pixels and a right end of 16 that BN6 has
once for all (`0x0872B850`, sent at `0x0801CBDE`), or a turn count's digit in
its place. Both are drawn in the face's own palette: 1 the frame, 2 what is
behind him, 15 a tone beside it. A mod's window is one picture, 43 to 47
wide. `src/core/crossmod_face.c` brings it to BN6's 46, keeps those three
colours at their numbers and cuts an end of his own, which a hook sends for
his face. Where the mod has only windows with a number in them
(`DEFAULT3`), the number is painted over.

## His charges

His loadout row (`BN6_FORM_LOADOUTS`, six bytes a form) names the power
attack of each charge. `src/core/crossmod_moves.c` says which by the
script's words: +3, B's, is 0x12 (SlashCross's slash), 0x92 or 0x93 (BN6's
own for Bass, family 0x5D and 0x38), or the plain row's. All are the same
routines in Gregar and its two hacks.

For one whose held chips charge, +1 and +5 (a Null chip's, `0x0800FB8C`)
are power attack 0x0E, an empty routine no loadout names. Its word in
`BN6_POWER_ATTACKS` is turned to Thumb of ours past the cartridge's end
(`chips_code`): it uses the chip as SlashCross's does (`0x080127C0`), then
by the chip's element sets up the swords' family 0x13, kind 0xB (a
LifeSword twice), or the cannons' 0x14, kind 4 (GigaCan's burst). Its
charge times are 50 frames. The chip charge's test asks a hook at
`0x08013248`, the chip's record in r0.

A Bubbler is power attack 0x13, empty and unnamed too, turned to
`bubble_code`: it sets up BN4's spread shot (family 0xD0, its chips' moved
in) as AquaSoul's does (BN4 `0x0800CF42`), with the chip's shot, kind 4.
Where BN4's chips are not in, the Cross has MegaMan's shot. Hell's Rolling for a held chip is 0x38 (`roll_code`): the chip used as above, then BN6's own
routine for it (`0x0801263A`) with other damage.

The poison wave is 0x4D, a plain shot's twin no loadout names
(`src/emu/crossmod_attacks.c`). `wave_code` sets up family 0x31, the wave
chips' (`0x080EE98C`, chips 92-94): +2 element, +3 one row, +8 damage, +0xC
the wave's parameters. The wave is the third kind's object 0x16
(`0x080C83B0`), each spawning the next (`0x080C8554`) with its own four
parameter bytes: the first picks a row of `0x080C8370` (sprite, animation,
frames a panel, what it makes of the panel), here 8, 11 frames and no
change; BN6 reads no other, so the third marks the wave as his and the
fourth is how long it poisons. Three hooks read them: at `0x080C8436` grass
on the other side becomes poison; at `0x080C84A8`, r0 what it struck,
whoever of the other side stands there gets a count in `BN6_COLL_POISON_TIMER`;
and at `0x0801A1A8`, where BN6 counts a poison panel's point from 6 down, a
count past 6 runs on a point each 7 frames. That byte is the battle's own,
so it goes with its object. The violet sprite is BN6's wave (list 4's 3)
with its one palette turned, made from the player's ROM.

A script's own
damage an Attack for that shot is put in by a hook at `0x08011A9E`, the
power attack 1 (`0x08011A7E`) having just set BN6's 10. The form's Buster
bonus is not in a charged shot's damage, nor in Bass's.

## His own charged attack

One of a mod's own (`src/core/crossmod_strike.c` has its numbers) is a step of the same family
(below), played by `src/emu/crossmod_blows.c`. Every panel it reaches is struck by BN6's sword hit, not drawn;
what flies is the third kind's object 0x16, the ground wave, its sprite the mod's: animation 1 as it
flies, 2 for what stands a panel ahead. 0xA6 in its third parameter marks it, the second says
whose it is, and the fourth whether it stands still or came from another row, so that a planet turns once. What stands
has no damage and no region, and is taken off on its frame: a foe who steps into it is not struck. A tornado's hit
has the bits of BN6's AirShot (`BN6_COLL_SETUP_ARG` 0x61), which push a panel back. `BN6_COLL_PUSH`'s 0x1118 is no push
but the bug that drains HP, MeddySoul's purple capsule's. FireMan's row is BN6's own flames. For a ride he leaves his panel: his collision is off and his
panel kept for him till he is back.

Against MegaMan the panels light 24 frames before it, `BN6_PANEL_LIT` of each.

## His own moves

A mod with a gun, a saber's three slashes or a shield of its own drawn
([Zero's own moves](../game/meta/custom-crosses.md#zeros-own-moves)) has each
as an animation past MegaMan's (`CrossmodMove`), a second sheet
(`EX_Skills`) read in after his own. `src/emu/crossmod_kit.c` puts them in:

- The combo and the shield are attack family `KIT_FAMILY` (0xCF, a free one
  of the table the Souls grew): five instructions of Thumb with two hooks,
  which each frame call BN6's own routines one after the other. All that
  lasts is in the attack's variables (r7) and the objects, so a state has it.
- Each slash is BN6's sword hit (`0x080D9A92`): kind 0 three times and SlashCross's
  0x10, which would fly on down the row. Its region is turned at `0x080D99B2` to 20 of the
  lists at `0x08019B78` (WideSword's and LongSword's together), the last's to 17
  (LifeSword's), and it stays where it landed (`0x080D9A2A`). The upper half
  of its damage word (r6, kept at its +0x2E) is 0x1E, a Sword chip's +0xA: the
  hit pass (`0x081D785A`) makes a counter only of a hit whose is not 0. Its second parameter, which BN6 reads nowhere, marks it ours: at
  `0x080D99A6` it is not drawn and, but for the last, leaves a flinch and no
  flash, which the next would pass through; `0x080D9A0A` would show it again
  as it blinks.
- The shield is power attack 0x3B's place (BN6's Shield, `0x0801216E`): guard
  is bit 0 of his collision's flags, as there. Thrown, it is BN6's ground
  wave (`0x080C8554`) with parameters of ours: its sprite his, over holes
  (`0x080C83E8`, `0x080C84A0`), turned round at the last column (`0x080C8508`).
- B and the one back: BN6 takes only the one back pressed anew within 8 frames
  of B, and only as he stands (`0x08013136`-`0x08013174`); its gun's requests
  go before this one's (`0x080F17AE`, `0x080F1812`) and one asked for in a
  step is lost at its end. So both are noted from every iteration's keys
  (`0x08012E2A`) and asked for at `0x08013136`, the gun's taken back, going on
  past B's shot at `0x080131D8`. Whatever B and Left
  did before becomes the Shield's 0x3B, but AntiDmg (0x3D): Reflect (0x8B),
  and the 0x8C Black Ace and Red Joker give MegaMan from the start (their
  Reflect is 0x37).
- His gun: the animation at `0x080EC7A2` and `0x080ED1A6`, BN6's flash at the
  buster's mouth left out at `0x080EC826` and `0x080ED1D0`. His sparks: the
  glow's sprite at `0x080E2274`.

## His chips

A chip he charges is power attack `0x2E` (`BN6_POWER_UNUSED6`, a twin of `0x2D` no loadout names), whose
routine is ours (`src/emu/crossmod_hold.c`): it uses the chip as BN6 does (`BN6_CHIP_USE`) and asks two hooks
what becomes of the attack it set up, at +8 its damage.

- **Stronger:** the damage at +8 by tenths. **Another chip's attack:** `BN6_CHIP_ROUTE` with its number, then
  the damage over it. **One of his own:** the strike's family, with its place in `CrossmodKit.boss`.
- **A step up:** BN6 has one for SlashCross's Beast Out, asked for by 1 at +0x1D of the attack (`BN6_HELD_STEPS`), which
  the hook on `BN6_HELD_SET` (`0x0800FBCC`) writes. It steps to Beast Out's lock: with none out (`BN6_AI_LOCK` 0) the
  three places that read it (`0x080E298A` its panel, `0x080E2994` held, `0x080E29A2` let go) are answered with the nearest foe's.
- **The afterimages** of a step load a Navi's sprite by his number (`0x080E4632`), which for one of ours is
  MegaMan's: past it, at `BN6_GHOST_LOADED` (`0x080E463C`), it is loaded again by whose it is (+0x4C).
- **The ice cube** is BN6's own (list 4's sprite 0, animation 2, its second palette) copied past the free space as
  a wave's sprite, with that palette in all eight places, as a wave picks its own.

**B and back:** `BN6_LEFT_POWER_SET` has his family put in place of the Shield's: AntiDmg's `0x5A` for 0x1E frames
(+0x10), Reflect's `0x2B` of kind 4 and look `0x114`, or a strike of his own with its wait at +5.

An [encounter's](../game/meta/custom-crosses.md#encounters) moves go the same way, each a strike in
`CrossmodKit.boss`, begun for the panel `kit_boss_next` was told.

## Where his hands and head are

BN6 keeps 34 points a body (`BN6_ARM_LISTS`, `0x44` bytes a record) for
what it draws on one: points 3 to 5 over his head, the chip's icon on the
first (`0x0801DBC0`), and those from 7 on mostly where a gun goes on his
arm. Each custom one has a record of his own past the free space, MegaMan's
with the first raised by how much higher his head is, as he stands, and
those of the arm (20 to 30 up) by how much higher the mod's `Buster` point
is (`crossmod_reach`; MegaMan's own are 38 and 25 over his feet in the mods
made over his pictures).

- The icon is asked for by his sprite's number, a gun by his name
  (`BN6_ARM_POINTS`, `0x08018810`), which is MegaMan's whatever he wears:
  the hook at `0x0801888C` answers both.
- A sword's blade has no point: its pictures are drawn to fit MegaMan's.
  `0x080BA60C`, as the blade is set up, moves it by the mod's last
  `ENDPOINT` of its swing, MegaMan's being 5 back and 36 up. A body whose
  arm is at MegaMan's height is left alone: there the point is for a saber
  of the mod's own (Zero, DiVE).
- In the top row a tall one's icon would be under the Custom gauge, which
  ends at line 16: `0x0801C100`, as it is drawn, stops it there and, with
  no room over his head, puts it before his face.

The Navis of a liberation in their own bodies have BN5's and BN6's records
and need none of it but the last.

## In MegaMan's place

`crossmod_hero` puts a run's character on form 0 as the run is entered, and
gives back what it changed when another run has none
(`src/layer/custom_hero.c` reads him). His data lie at the end of the same
room, each part at an address of its own that never moves: a checkpoint
holds the field sprite's pointer. Where a run's character is gone, a copy
of BN6's own field MegaMan stands there instead.

- **In battle:** form 0's sprite number (`0xF5`) and overlays. His sprite
  has five palettes, as BN6 picks one of MegaMan's by itself (`0x0801002C`):
  the second paled, the fifth brightened for Full Synchro, the rest alike.
  A swing keeps step with BN6's from its end: BN6 holds the last picture,
  the arm raised, for half of it, where a mod may give all four the same
  time. Pictures with a `Hilt` point have no arm drawn, as Hub OS puts it
  on with the sword, and are left out.
- **What shares his depth** (a barrier, an aura) BN6 draws over the first
  part of his picture and under the rest. MegaMan's first part is his
  shadow alone, so a mod's is too: the one drawn in its pictures
  (`shade_find`, a dark colour, the most of what is at his feet as he
  stands) is taken out of them, and MegaMan's is put under a picture with
  none. Where his boots have the shadow's colour only its wide runs are.
- **On the field:** the word of list 6's entry 0x37 (`BN6_LOOK_FIELD_WORD`).
  A mod drawn in the four ways between the grid's alone (Serenade) shows the
  nearest of them; one with more pictures than `CROSSMOD_HERO_FIELD` holds
  (PlantMan) runs in its walk's.
  BN6's MegaMan has 73 animations there, looked at one by one against the
  mods' states: 0-7 standing and 8-15 walking (up, up right and on round),
  16-23 running, 24 holding up what he got, 25-32 coming and 33-40 going,
  41-44 ready to fight, 45 spun in, 46-49 on guard, 51-54 shooting, 58-62
  and 71-72 lying, the rest standing. `crossmod_field.c` keeps each one's
  pictures' count and times. A mod's shadow is drawn in its pictures.
- **In a chat box:** list 8's entry 0x37 (`BN6_LOOK_MUGSHOT_WORD`): one
  picture of 40 by 48 in four objects, and lists of 8x8 tiles laid over it
  for the eyes and mouth, which three step tables turn (still, blinking,
  talking). The tiles that differ between the mod's pictures are those; 54
  at most, as BN6's largest has.
- **His emotion window:** BN6 asks his mood only where his byte in
  `BN6_FORM_MUGSHOTS` is 0 (with another the window keeps to that face,
  `0x0801CB58`), so it stays 0 and a hook at `0x0801E6BA` turns the face of
  the mood (`0x0801E6F4`: 0 plain, 1 angry, 2 worn out, 3 Full Synchro, 4
  dark) into his own, numbered after the Crosses'.
- **In a Cross:** each Cross's form has his sprite number and a palette of
  his own past the first five (`CROSSMOD_TINTS_FROM`), `crossmod_tint`'s
  for that Cross, and his emotion windows.
- **On the PET's status page:** list 9's entries 0x1A and 0x1B
  (`BN6_LOOK_STATUS_WORD`, `0x08032784`), which name MegaMan's battle
  sprite a second time; that page draws it from there. The hacks head the
  page MEGA MAN in tiles of BG1; `src/director/status_name.c` sets his name
  there, in the map the game copies up each frame (`BN6_BG1_SCREEN`).
- **In BN6's own lines:** a chat box reads its next letter at `0x0803FF2C`
  (its twin at `0x08040044`), r4 the place; a text drawn whole, a chip's
  description, at `0x08046162`, r0 the place. A hook on each turns
  "MegaMan" to his name, kept at the end of his faces' room, and back to
  the line after it. Shown on the status page's own line with MegaMan
  written into it for the test.
- **His charges:** in no form they are his NaviStats', not a loadout row's,
  set as a battle begins (`0x0800FEEC`) and again as they change
  (`0x0800FF5E`, the same instructions `0x72` on). Hooks at `0x0800FF20`,
  `0x0800FF26` and `0x0800FF32` and their twins put his in.

The other players' copies of MegaMan on the net are made from the
cartridge's sprite (`look_sprite.c`), never from his.

## A Navi of the games'

**On the field** BN6's playable Navis, BN5's among them, have MegaMan's first 51
animations under his numbers (0-50) and none of his story's past them;
`src/core/navi_field.c` widens one to MegaMan's 73 with his stance, and
`crossmod_install` puts it, his portrait and his name where a character's go.

**In battle** BN6 plays twelve by itself. `NaviStats` +0x29 is whose they are: 0
MegaMan, 1-5 HeatMan, ElecMan, SlashMan, EraseMan, ChargeMan, 6-10 Falzar's five, 11
ProtoMan. The player's spawn adds it to 0x1A0 for his NameID (`0x08007582`,
`BN6_PLAYER_WHO`), whose row at `0x080182C4` (kind, AI) has the AI of the
player's kind: his own states in the table `0x080EB808` names, his sprite
(`0x0800FC9E`), element, window and navi chip all follow.

`BN6_PLAYED_NAVIS` (`0x080210DD`) has 16 bytes a Navi to begin his stats with. With
no form on, `0x0800FEEC` reads three of the moves among them: +5 (its byte 9) the
attack B held lets go, +7 (byte 10) the one on B and back, +0x39 (byte 15) what A held does
with a chip. Their damage is at `0x080212D4`, two bytes each, the base and what each Attack adds
(`0x08010D04`, `0x08012642`): HeatMan 20+20, ElecMan 40+20, SlashMan
10+10, EraseMan 50+20, ChargeMan 20+10 a car, ProtoMan 60+20, and BN6 counts
Attack from 1.

`src/emu/navi_played.c` writes those four bytes, and no other, into the battle's own copy as
the player is spawned, never the run's NaviStats: nothing of it is in a checkpoint. Over a link
it does nothing.

## Against MegaMan

`crossmod_rival` has a character's data ready beside the run's, and `src/online/rival_field.c`
puts a player of BN6's kind on side 1 in an enemy's entry of the battle's list (`BN6_SPAWN_ENTITIES`),
with a `NaviStats` and a hand of chips of his own; his keys go into his AI at
`BN6_KEY_COPY`, `rival_brain`'s. `BN6_OPPONENT_CHIP` (`0x0801EB18`) would show the name of
the chip he uses: it returns at once. The panels light by BN6's own routine
(`BN6_PANELS_LIGHT`, `0x0800CCD4`: a column, a row, a pattern of the table `0x08019B78`),
called each frame of a wind-up as its swordsmen do (`0x080F613A`, `0x080F620A`), and blink
four frames on and four off by its own drawing (`0x0800C79A`).

**His chips** are BN6's by their number, used by side 1 as a link's other player uses them. Those of
`src/online/rival_moves.c` were each seen to work and to strike from there. SF Black Ace and Red Joker have the same kinds
at those numbers, ten of them with other damage or looks.

**What he does not show:** the icon over him is left out by its own hook, for his sprite. The sparks of a charge are an
object of their own: at `0x080E2206` (`BN6_GLOW_STAGE`), where it takes up its next stage, a hook goes to
`0x080E223C` (`BN6_GLOW_DONE`) with stage and sound left alone.

## Beside MegaMan

A [buddy](../game/buddies.md) is a player on side 0. One of the player's characters is in the room a rival has, so a run has
one of the two at a time; `kit_beside` tells the kit which object he is and where his stats are. Both are asked for at
`BN6_SPAWN_ENTITIES` and `BN6_KEY_COPY`, where one hook fits an address: `src/emu/hook_pair.c` calls each in turn.

His HP is in BN6's list of plates for the enemies' (`BN6_HP_PLATES`), one free entry made his each
frame he has none: the object, the HP shown, and the four digits in its tiles, 0x0B each for none drawn yet.

## Full

What a mod has built in ([Full](../game/meta/custom-crosses.md#full-his-mods-programs))
goes over the stats BN6 makes, not into the board:

- **Made:** `BN6_NAVICUST_RELOAD` puts MegaMan's NaviStats back to his own and
  runs each program (`0x0813E464` the table) and bug over them. A hook at
  `BN6_NAVICUST_COMPILED` (`0x0813E262`, `BN6_NAVICUST_COMPILED_OP` its
  instruction), after both, adds the character's
  (`src/emu/navi_traits.c`), so NaviCust's RUN and a map's load keep them.
- **The fields** each program's routine writes (from `0x0813E5EC` on, r1 the
  field, r2 the value): SuperArmor +0x23, the Custom level +0x0A, MegaLevel
  +0x0B, GigaLevel +0x0C, 1stBarr +0x06 (`BN6_NS_BARRIER`), B and Left
  +0x07 (`BN6_NS_LEFT`: 0xFF nothing, Shield 0x3B, Reflect 0x8B, AntiDmg
  0x3D), FloatShoe +0x1B, AirShoe +0x1C, UnderShirt +0x1D, NumbrOpn +0x61,
  the buster's three +0x01 to +0x03 (4 each at the most). The barrier is
  put on him as his object is set up (`0x080138D2` reads +0x06).
- **On a hit:** object_subtractHP (`src/director/battle_hurt.c`) has the
  damage doubled, or an element's part of it again from the collision's
  damages by element (`BN6_COLL_ELEM_DAMAGES`). BN6's UnderShirt looked
  at the single hit, so the same is done for the double one. A loss by no
  hit with the poison panel's count up takes nothing where his mod says so.

A Mettaur's wave was seen to take 20 of Hub's 50, the next ones to leave
him 1, his Custom screen to deal eight.

## The hooks

`src/emu/bn6_crossmod.h` names each address and the bytes it expects; with
one that differs nothing is installed. They give his sprite for his
number, answer for his form where BN6 asks "is this SlashCross", play his
own slash, keep a summon or a button of the form he stands on away, and
count his chip bonus.

On gpSP, whose copy of a ROM has to be a power of two in size, that room is
absent. Online the party's copy of the ROM is the cartridge's again
(`crossmod_strip`), so both sides stay alike.
