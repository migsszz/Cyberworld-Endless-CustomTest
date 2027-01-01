---
type: ROM Map
title: "Hacks of BN6 in its slot"
description: "How a ROM hack of Cybeast Gregar larger than its 8 MB cartridge stands in BN6's slot in a build with the wide layout (`WIDE=1`, `src/core/rom_hack.c`): SF Black Ace, what its patch changes under the engine, what that switches off, its Crosses, how the ROMs screen takes it, and what is not done."
tags: [rom, bn6, hacks, free-space]
generated: { by: claude-code/claude, at: 2026-12-31T05:30:00Z }
sources:
  - id: gregar
    resource: "Mega Man Battle Network 6: Cybeast Gregar (USA), BR5E, SHA-1 89fe0bac4fd3d2ab1d2ca35e87ef8b1294a84cd6"
    title: "The cartridge the patch is made for"
  - id: ace
    resource: "BA_SF_Black_Ace_Beta_Patch.ips applied to it, 15,699,960 bytes, SHA-1 230148e1d24b64a1806b3c0ea7653ae0799280ba"
    title: "The patched ROM"
  - id: joker
    resource: "BA_SF_Red_Joker_Beta_Patch.ips applied to it, 15,699,960 bytes, SHA-1 cd55e4d55f043bd53dd460c7d3ad76e9be0f48bc"
    title: "The other version, patched"
---

# Hacks of BN6 in its slot

A prototype, off unless a build asks for it: `make WIDE=1`, or
`CYBERWORLD_WIDE=1` with `build.py` for the packaged ones, desktop and
Android. Each keeps its usual folder there, so start from a clean one.
`CYBERWORLD_REPO=owner/name` points the AppImage's updates at a fork's
releases. The player brings the patched
ROM. Neither it nor its patch is part of this project.

A hack keeps the cartridge's game code, so `rom_hack_of`
(`src/core/rom_hack.c`) tells it by its size and then its SHA-1. Two of one
size are told by a byte first (`ROM_HACK_MARK`, `rom_patch_hack`). It borrows
the USA cartridge's `RomLayout`, with its own name and digest
(`hack_load`, `src/core/rom.c`).

## The wide layout

Gregar ends at 8 MB, and the engine keeps [its own data](../engine/emulation/free-space.md)
in the 8 MB after it. A hack's additions stand in the same place. In a
build made with `make WIDE=1` (`CW_BN6_WIDE`, into `build/host-wide`):

- `EMU_FREE` is `0x09000000`, not `0x08800000`. The plan's regions keep
  their distances from it, so the plan is the same.
- `EMU_ROM_SIZE` is 24 MB, not 16. Every core's copy grows by 8 MB.
- `ROM_SIZE`, what is held of each game, is 16 MB. A cartridge's file is
  `GBA_ROM_SIZE`, and what follows it is `0xFF`.

A moved recipe that names a place in the free space writes it as a distance
from `EMU_FREE` (`free_text`, `tools/xrecipe.py`). The unmodified cartridge
plays in a wide build too.

gpSP masks a cartridge address by the copy's size, which has to be a power
of two, so the PSP takes no wide build (an assertion in `emu_gpsp.c`).

## SF Black Ace

Compared byte by byte with the cartridge.

| What | Found |
| --- | --- |
| Changed below 8 MB | 231,040 bytes |
| Added past 8 MB | to `0xEF8FF8`; 106 of the plan's 123 ROM regions overlapped it |
| BN6 addresses the engine names (`src/emu/bn6*.h`) | 19 of 1,068 on a changed byte |
| Chip records (`chip_data`) | 377 of 411 changed |
| Empty song slots | 32 of BN6's 75 filled |

What the engine finds changed it leaves alone: each installer reads the
bytes it stands on first.

- `0x029EF6`, `0x029F28`, `0x029F38`, `0x029F3A`: the Cross list. Falzar's
  five are not listed beside Gregar's (`crossselect.c`).
- `0x00FCBC`, `0x0108B8`, `0x01E700` (forms), `0x0188B0`, `0x014C8E`,
  `0x01CD04`, `0x01CD74` (looks): what BN5's Souls check before they go in
  (`soulproxy.c`, `soullook.c`).

What stands on it all the same:

- The PET menu's words (Options, Forms, Colours, NaviLog) are cut from its
  labels' letters. The hack's first row reads CardFolder, with `Ca` and
  `rd` touching, so `lettered` (`src/director/pet_options.c`) takes C, i and p
  from SubChip and F, l and r from their places there.
- Its Crosses are its own, under other form numbers (below).

### Its moved art

Four of MegaMan's pictures and the title stand past 8 MB. The engine draws
them itself on the PET, the battle's emotion window and the title, so it
follows the ROM's own words to them (`moved_pals`,
`src/emu/look_palette.c`), and the title's three places are named with the
hack (`src/core/rom_hack.c`).

| Art | Named by | Cartridge's | The hack's |
| --- | --- | --- | --- |
| Battle sprite | `0x08031CEC` | its own | `0x08800360` |
| Field sprite | `0x08032270` | its own | `0x08D0DC8C` |
| Chat box's face | `0x08032674` | its own | `0x08D98ED0` |
| Emotion window's faces | `0x0801CD04` | its own | `0x08AA7CBC` |
| ... their palettes | `0x0801CD74` | its own | `0x0885F090` |
| Title's tiles, map, palette | the load list at `0x02FCD8` | `0x7F3040`, `0x7F7CFC`, `0x7F2E40` | `0xDE660C`, `0xDEA364`, `0xDEA8B4` |

His colours stand at other indexes, so what Colours paints is a set of
bits for each picture (`RomHack.look`, `look_ramp`): battle and field
armour 2-4, suit 5-6, accent 13. The chat face's armour is 3, 7 and 9, its
accent 11 and 14. The emotion face's armour is 8 and 14, its accent 11
and 13.

The PET menu's panel is three tabbed boxes, not one frame. `strip`
(`src/director/pet_menu_frame.c`) samples them from their own columns and
copies the labels by their ink.

Two things look odd and are the hack's own data. STATUS has black bars
behind MegaMan: its backdrop uses palette 4, whose colours 5 to 8 the
game's own load leaves black. Its Library numbers eight more chips 1.

### Its title

The logo is lifted off its starfield by a flood fill from the edges
(`src/scenes/title_hack.c`), its 3 taken out and the infinity mark put
there, smaller, since the name runs nearly to the picture's edge.

### Its Crosses

Each of Gregar's five Cross flags gives one of the hack's. Its list reads
the form each row commits from a table of its own, `0x087FE370` (`06 09 08
0a 07`), named by the literal at `0x08029F64`. The names are the ones its
rows' art spells. Element and weakness are its tables' by form
(`0x080108B8`, `0x080108D1`), and the chip bonuses its routine's at
`0x0800EF34`.

| Flag | In it | Form | Element | Hit twice as hard by | Chips |
| --- | --- | --- | --- | --- | --- |
| HeatCross | Libra | 6 | none | Breaker | |
| ElecCross | Corvus | 9 | Fire | Aqua | Fire +30 |
| SlashCross | Cancer | 8 | Aqua | Elec | Aqua +30 |
| EraseCross | Gemini | 10 | Elec | Wood | |
| ChargeCross | Ophiuca | 7 | Wood | Fire | |

Where the last column is empty no chip bonus was found, and the game says
none. Beast Out in no Cross is form 12, where the cartridge's is 11 (the
literal at `0x080293E0`).

`RomHackCross` (`src/core/rom_hack.h`) holds this table. A form read in a
battle is turned into its Cross's number as it is read
(`rom_cross_of_form`), so records, the second screen and the words after a
battle go by the Cross. What follows:

- A guardian without a Cross of his own gives one by element, so a Fire
  Navi's data gives Corvus. The five Navis with one still give theirs:
  HeatMan gives Libra.
- The Ember folder opens for a guardian deleted in Corvus, its Fire Cross.
- [The tricks in an area's game](../game/field-games.md) stay with the Navi
  whose data gives the Cross: the engine glows sooner for Ophiuca.

## SF Red Joker

The other version of the same hack: 12,190 bytes are not SF Black Ace's, in
63 stretches at the same places. Chips, Navis, sounds, foes, colours and the
map of its parts are the same, so it shares SF Black Ace's rows in
`src/core/rom_hack.c`. Both hold all ten forms. What differs:

| What | At | SF Black Ace | SF Red Joker |
| --- | --- | --- | --- |
| Forms in the list, by row | `0x087FE370` | 6 9 8 10 7 | 4 1 5 2 3 |
| Beast Out in no Cross | `0x080293E0` | 12 | 11 |
| Title's tiles, map, palette | the load list at `0x02FCD8` | `0xDE660C`, `0xDEA364`, `0xDEA8B4` | `0xDEA994`, `0xDEE708`, `0xDEEC48` |
| Faces by form in Beast Out | `0x0801E700` | the cartridge's forms' and its own | the same, by its own forms |
| One face of the chat box's list | `0x080326F8` | `0x08AE300C` | `0x08E603FC` |

The rest is the list's art, its palettes and text, and copies of the same
form numbers.

| Flag | In it | Form | Element | Hit twice as hard by | Chips |
| --- | --- | --- | --- | --- | --- |
| HeatCross | Cygnus | 4 | none | Sword | Null +10 |
| ElecCross | Taurus | 1 | Fire | Aqua | Fire +50 |
| SlashCross | Virgo | 5 | Aqua | Elec | |
| EraseCross | Crown | 2 | Elec | Wood | Elec +20 |
| ChargeCross | Wolf | 3 | Wood | Fire | Sword +30 |

Its bonuses are by the same routine at `0x0800EF34`, element and weakness by
the same tables. Its saves are kept in `red-joker`. The title's subtitle and
mark take its own palette (`art_joker`, `src/scenes/scene_title.c`), and the
number taken out is blue. Checked in play on 31 December 2026: the five
forms, their faces, Beast Out, the title and the PET's Forms page.

With both in the folder, the Add-on line turns through SF Black Ace, SF Red
Joker, Unified and none. A on BN6's slot of the ROMs screen turns through
the two alone and the cartridge.

## Both versions' forms

Unified (`bn6_rom = unified`, the owner's call) plays both versions as one,
with all ten forms and either's Beast Out: Black Ace, its title and its
folder of saves, and Red Joker's five beside its own (`rom_hack_unified`).
A version chosen by name lists its own five. Unified needs both in the
folder, as patches or patched ROMs. With one gone it plays as Black Ace
alone. The start reads the other
version's file (`rom_hack_twin_read`, `src/core/rom_hack_parts.c`), checks
its SHA-1 and keeps `0x6E5900` to `0x72B000` of it in memory: the list's rows
and Beast Out's pictures, the only parts of it the one that plays lacks.
This is the add-on's Crosses part. The file is read for its Sprites too,
whichever version plays, as the ten's looks are both versions'
([in parts](#in-parts)).

- **The list.** The other version's five are Crosses 6 to 10, in the place
  Falzar's have on the cartridge (`src/emu/crossselect.c`), under flags 0xE7
  to 0xEB. A run earns, keeps and marks them the same way: five at a time,
  chosen on the PET's Forms page. The two tables of forms, `0x087FE370` and
  `0x087FE378` (each less one), are made anew with ten rows, and the words
  naming them, `0x08029F64` and `0x08028B6C`, point there. The hack's list
  code is two bytes longer than the cartridge's from its store on.
- **The count** behind the button tests a Cross's used bit by its row, where
  the hack sets it by form. It is answered by form here.
- **R on a row** did read past the hack's table for its text. With
  ten listed it does nothing, as the texts there are the cartridge's Crosses'.
- **Beast Out** (`src/emu/crossfinal.c`): both bodies and both sets of attacks
  are in either ROM. SELECT on the Forms page turns between Black Ace and
  Red Joker once the run has Beast Out. It writes the form at `0x080293E0`
  and BeastOver's at `0x080293E4`, the faces of both, and four pictures: the
  button at `0x6E5950`, its card at `0x720F70`, that card's palette at
  `0x723750` and `0x72A8D8`. The choice is the run's, `run.cross_active`'s
  top bit, so older saves read as the version's own.
- **Saves** stay in the folder of the version that plays. A run that has
  earned ten and is continued with one version alone lists that version's
  five, and has the others again once the file is back.

Checked in play on 31 December 2026, in both versions: the other five picked
from the list, each pixel for pixel over 1,000 frames of a fight and its charged
shots as in its own version, both Beast Outs
from the button, a swap and a Beast Out kept through CONTINUE, and CONTINUE
with one version taken away.

## Its chips and sounds

The hack fills places the cartridge leaves empty, and the engine keeps things
of BN5's and BN4's in the same places. Its own stand where it wants them:

- **Attack records 203 to 207 and chips 286 to 290** (`RomHack.chips`):
  its enemies' attacks read their damage from the first five, and the
  others are DrkSword, DarkThnd, WariorRoll, DarkRrch and DrkBanon, Mega
  chips of its own. With BN5's records in 203 to 207, LifeVirus hit for 40
  where the hack has 400. What the engine has there, BN5's AirHoc, WideSht1
  to 3 and Spreader, and BN5's DarkChips in the other five, sits out with
  the hack (`src/core/chips.c`, `darkchips.c`). Their pictures stay too.
- **Twenty-three sound effects**, 0x58 to 0x172 (`RomHack.sounds`), which its
  code plays by number. BN5's and BN4's sounds stood over them. The hack's
  are copied past them in the song table, and a sound asked for by the
  hack's code plays the copy (`src/emu/hack_sounds.c`, at `0x0800061E`).
- **Eight routines of its Crosses** that split a chip's id at nine bits
  (`RomHack.splits`), widened to the engine's ten (`xchips_wide.c`).

The hacks gave 75 chips other codes and left the cartridge's in the lists
that give them. `GiveChips` files a code a chip has none of under its first
(`0x08021C7C`), so the RESULT, a shop or a trader named one code and the
Folder another. As a hack loads, in memory, its enemies' drops
(`0x080AC718`), shops and Chip Order (`0x08047D70`), traders' prizes
(`0x0804CDE0`) and preset folders (`0x080213AC`, `0x0802158C`) name a code the
chip comes in (`rom_hack_codes`): 507 places in each of the two, none in the
cartridge. The chip given is the same as before.

Checked against the untouched hack in lockstep (`tools/rom_lockstep.py`'s
player), 31 December 2026: every enemy record, and the charged attack of each
Cross and Beast Out, give the same battles frame by frame. Its TaurusFire
stands in his flame's pose for seconds with the flame out for under half a
second in the untouched hack too.

## Its foes

Compared record for record with the cartridge's (`enemy_record`,
`src/core/data.c`), 185 of its virus records differ, in HP and never in
damage: Shrubby2 has 320 for 160, Shrubby3 420 for 210. Fights last
longer, so more blows land.

Its Navis' first versions mostly keep their HP, and their EX and SP
versions have more. Guardians are drawn by HP
(`pacing_guardian_band`, `src/core/pacing.c`), so the hack can draw another
guardian from the same seed. SlashManEX has 1500 for 1200, over the fourth
act's 1000 to 1300, and seed 7's short net has Colonel where the cartridge
has him: `liberation-route/short-nest` fails on the hack for that alone.

## Its Navis

The hack's patch gives thirteen Navis another battle body and name, and none
of them an overworld sprite: ProtoMan's on the map (list 6's `0x3B`) is still
ProtoMan's, while his battle sprite and face are RogueNoise's.
A scan of what the patch adds past the cartridge's 8 MB found none left
unlisted either.
`RomHackNavi` (`src/core/rom_hack.h`) holds a row for each.

- On the map those in the place of Gregar's Navis keep the cartridge's
  overworld sprite, the owner's call: RogueNoise walks up as ProtoMan. The
  five in the place of Falzar's, whom Gregar has none of, stand in their
  battle sprites as those do on the cartridge (`guardian_body`,
  `src/layer/guardians.c`).
- Which battle sprite is his is read from his battle record (the list and number at
  struct1's start, `BN6_NAVI_REF_STRUCT1`), as the hack's are not all at
  their own number: ClockMan's is list 1's `0x1E`, DreadJoker's list 2's 6.
  BugStyle's record names one that draws nothing. His battle draws list 2's 9.
- The names are spelled out from its eight-letter table at `0x6EED00`.
  WodImpt stays as it is there: what it is short for is not known.
- Its patch draws faces for TaurusFire, WolfWoods, JackCorvus and
  RogueNoise. The other nine are cut from their battle sprites
  (`src/layer/portrait.c`).

They still say the cartridge's Navis' lines, and ProtoMan's duel is still
told as ProtoMan's.

### Its Navis as allies

Neither hack touches BN6's table of its playable Navis' attacks
(`0x080210DD`, 16 bytes a Navi, the same in the cartridge and both hacks):
what they rewrote is the Crosses' (`BN6_FORM_LOADOUTS`, the same rows in
both). So a [Liberation ally](../game/liberation/mode.md#their-own-bodies)
takes his form by who he is, not by his Cross's place in the list
(`lib_body_form`): TaurusFire 1, WolfWoods 3, JackCorvus 9. ElecMan and
ChargeMan have no Cross there, and have BN6's ElecCross's and ChargeCross's
attacks written over the hack's row for the battle (`CrossmodMoves`).
ChargeMan's takes 120 frames to fill where the cartridge's takes 90: the
hack's own time for attack 0x27.

BN5's twelve have BN5's Souls' moves. Their proxy is form 8, CancerCross's
here, so the hack's rows are kept as the Soul is armed and given back at
the battle's end (`soulproxy_arm`). With the Crosses off the cartridge's
rows stand but the name tabs are still the hack's (Sprites), so either
switch counts (`soulproxy_hacked`). MegaMan himself unites with none of
them there: the hack's faces run on past BN6's 23, where the Souls' go.

## On the ROMs screen

The hack fills BN6's slot there under its own name. Dropped or picked, it is
copied into the ROM folder as `bn6-black-ace.gba` beside the cartridge's.

- With no BN6 in, it goes in at once.
- With the other BN6 in, the one picked plays from the next start, as the
  game holds pointers into the one that is in. A on BN6's slot turns the
  choice over while both are in the folder, and otherwise asks for the
  one that is not.
- The choice is `bn6_rom` in the data folder's `settings.ini`
  (`rom_choice_write`): `cartridge` or the hack's folder. Without one, a
  folder that holds both gives the cartridge, so nobody's saves change
  under them. A folder that holds the hack alone gives the hack.
- On Android the app's own look takes it (`RomLook.HACKS`), told from the
  cartridge by its size. Both can be kept, and A on BN6's slot chooses.
- [Sharing with another device](../engine/rom-sharing.md) leaves it out.

## As a patch

The hack's `.ips` does in place of its patched ROM. It is the smaller file
and holds no whole game. `src/core/rom_patch.c` makes a known patch read as
the ROM it gives, so whatever looks for ROMs takes one.

- It is told by its size (`RomHack.patch_size`), and what it gives by the
  hack's SHA-1, as a patched file is.
- The cartridge it changes, Gregar (USA) unmodified, is the one that is in,
  or the first in the patch's own folder with that SHA-1. The result is
  made in memory at each start. Neither file is written.
- On the ROMs screen it can come before the cartridge, after it or in the
  same drop. A copy is kept as `bn6-black-ace.ips` beside the cartridge's.
  The cartridge it changes is looked for beside it, then beside the hack that
  is in, so Red Joker's can be added while Black Ace plays. Both patches of
  one drop are kept, and the last is the choice. Patches may also sit in a
  folder of the ROM folder, such as `Patches/`, one level down
  (`rom_patch_each`); its cartridge is then looked for in the folder above
  (`rom_patch_home`). A folder picked or dropped keeps every known patch in
  it without choosing one. The Add-ons page's Patches line says how many are
  found and which is not, and A chooses their folder (`PICK_PATCHES`): what is
  in it is copied to the ROM folder. Android looks in the folder chosen at each start
  while a hack's patch is missing.
  With no BN6 in and both files in one folder, dropping the patch keeps the
  patched ROM instead.
- Android takes it the same way (`RomLook.PATCHES`).
- A zipped patch is not read, and one the build does not know is refused.
  A new patch needs a row in `src/core/rom_hack.c` first.

## In parts

Options' Add-ons page, under ROMs on the title, turns the hack on and off
(the same choice the ROMs screen makes) and each of seven parts of it:
Sprites, Sounds, Music, UI, Enemies, Chips and Crosses. The start puts the ROM together
(`src/core/rom_hack_parts.c`), so a change plays from the next start on,
and the page's box says NEXT START until then.

- **Enemies** is its viruses' and bosses' movesets, HP and names
  (`rom_hack_navi`).
- **Chips** is its chips' records, pictures and words (`rom_hack_chip`), its
  NaviCust programs and MegaMan's plain buster. The two were one part,
  Mechanics, until the owner asked for them apart. An `addon_mechanics = off`
  in an older `settings.ini` turns both off.
- **A stretch can be several parts'** (`RomHackSpan.parts`), and is the hack's
  with any of them on. Enemies and chips strike through the same attack
  objects (`0x0BA470` to `0x0F1800`), and the Crosses' shots run through some
  of them. So with one of the two on, a few timings and sounds of the other's
  are the hack's.
- **Crosses is what the forms do and nothing of how they look**: which are
  listed, their charged and B attacks, elements, weaknesses, chip bonuses
  and passives, and Beast Out's (`rom_hack_cross`, `rom_cross_of_form`).
  Their stretches among the code are in `black_ace_map`. The biggest are `0x0117D8` to `0x012E1A` and `0x02035A`
  to `0x0209CC`. The sounds only the hack's own code plays are there with
  any of the three.
- **A Cross's shot is a chip's record by number**, through MegaMan's table of
  attacks (`0x0117D4`, 148 routines). Cancer's bubble is record 380, which on
  the cartridge is an ice cube, so with the cartridge's chips the Cross threw
  that. With Crosses on and Chips off each such routine is made anew past the
  hack's file with a copy of the hack's record (`attacks_mix`). 203 to 207,
  which more of its code strikes with, are the hack's with any of the three
  (`RomHack.attacks`).
- **The hack's charged shots are for the hack's enemies**: 100 to 160 damage
  from the start, whatever the Attack, where the cartridge's Crosses begin at
  20 to 80 and grow with it. With Crosses on and Enemies off each of the nine
  strikes as it does with a damage of BN6's kind (`RomHack.shots`,
  `shots_mix`), the owner's call of 1 January 2027: its entry of MegaMan's
  attacks is led past the hack's file, where the attack it was runs and
  `0x08012642` (a base and so much an Attack) then sets the damage at the
  attack's `+8`. At Attack 1 and 5: Libra and Virgo 50 and 130, Taurus 50 and
  110, Crown 60 and 140, Corvus, Cancer and Gemini 40 and 80, Ophiuca two
  hits of 25 and 65, Cygnus twelve of 5 and 9. Wolf's is SlashCross's
  routine already (80 and 160) and stays. Measured at Attack 1 on one
  virus in mGBA, all ten, with Enemies on and off.
- **Sprites has the Crosses' looks**: the emotion window's faces (the words
  at `0x01CD04` and `0x01CD74`, the face by form at `0x01E700`) and the
  rows' name tabs (`0x6E5D50` to `0x6E7510`), the owner's call. The
  windows of BN6's own Navis, before those faces from `0x72AF50`, go with
  them: a Liberation teammate is in one.
  `rom_cross_look` gives each Cross the look of the hack's form with its
  form's number, from the ROM that plays or the other version, so HeatCross
  is headed TAURUS with the hack's Sprites on the cartridge's Crosses. With
  one version alone in the folder the five it lacks keep the cartridge's
  tab. With Sprites off the hack's Crosses wear the cartridge's look by
  the same rule. Falzar's faces and tabs are then made from the unmodified
  cartridge (`rom_as_cartridge`): made from the mix they came out in the
  hack's body colours.
- **A part that is off is put back** from the cartridge, whole and
  unmodified beside the hack, after the hack's SHA-1 is checked. Without
  the cartridge the hack plays whole, and the page says what is missing.
- **Enemies strike with chips by number too**, through `0x080126E4`, 14
  places in their code and the player's own picks. With one of Enemies and
  Chips on, that entry is led past the hack's file, where a caller above
  1 MB is an enemy and reads the records of its own ROM (`strikes_mix`).
  Without it three of 24 enemies struck with the other game's move. The name such a move shows is still the player's chip's.
- **What stands past 8 MB stays**, as only the hack's own tables and code
  name it. The 8 MB below are cut in stretches, a part each
  (`black_ace_map` in `src/core/rom_hack.c`), the song table row by row: a
  song on player 31 is Music, any other a sound.
- **What a record names goes with the record.** Chip pictures and icons
  (from `0x6F3000`) are Chips', not Sprites: the hack's code names its
  own palettes past 8 MB for them. The faces move with the words that name
  them and their palettes, as a cartridge's face under the hack's came out
  in wrong colours. The HP box's map (`0x01EE06`) is UI's, as its art is.
- **A sprite is taken only where it fits the code.** A move asks for an
  animation by number, and a sprite with fewer than the one it stands for
  ran into data and froze the fight. One with as many can still be blank
  where the other draws: ElementMan (`0x031DE4`) was unseen under the
  cartridge's code, as the hack put another Navi there. Entry by entry of
  the sprite lists (ROM `0x031CEC` to `0x032970`), the chosen game's sprite is
  used if it has at least as many animations and no more than one in eight
  of them blank where the other's is drawn (`sprite_fits`).
- **What a Cross wears goes with the Crosses.** The words of the armour over
  his body (`cross_worn`) hold whole figures in the hack, and those of the
  barrel and the shield on his arm are blank in part. The blank rule leaves
  them out. The ring that stands for a place with no sprite (`0x4DC040`) is
  blank with any part.
- **The hack's figures have other poses.** 18 to 22 are an axe, a dash and a
  dive on the cartridge, and a shot, a hurt and unfinished lunges in the
  hack. With Sprites on and Crosses off, ChargeCross drew up in the hurt
  one. There the poses are turned into a stand and the sword's swing
  (`RomHack.poses`). GroundCross going under the floor on its charged shot is
  BN6's own move.
- **A chip's Navi** and the boss of his number draw the same entry of the
  Navis' sprite list (list 2, `0x031DA4`), and the code that calls him up
  (`0x0B9AA2` to `0x0C3F88`, its entry's number in a `movs`) is the hack's with
  Enemies or Chips. So with Enemies off the CncrBbl chip called DiveMan, whose
  boss needs more poses than Cancer has, and DredJkr and BugStyle were SpoutMan
  and GroundMan. With one of the two on, each such chip now has an entry of its
  own among list 9's blank ones (`chip_navis_mix`), list 9 as none of the
  engine's moves it. What he brings with him, DiveMan's water (`0x0CC5E0`) or
  ElementMan's rods, is an object the boss has too, so its sprite is told by
  whose it is as it loads (`src/emu/hack_chip_navis.c`, at `0x080026E4`).
  With Chips off and Enemies on, GroundMan's chip keeps the hack's attack, so he
  stands in DreadJoker's poses.
- **Saves go with Chips**: on, the hack's own folder, off, the player's BN6
  saves. A save holds chips by number, and many numbers are other chips in
  the hack, so the folder is no part of its own. A run begun with other parts goes on, its map made
  again as it is continued. Online play stays off with any part of the hack.

How the map was found: each changed stretch by the code that reads it, then
by its picture. On a ROM with UI alone, each other stretch was laid in by
itself in mGBA and the PET opened, which put `0x6A0000` to `0x6E5D50` and
the PET's code `0x120000` to `0x139000` with UI. Checked on 31 December 2026
in lockstep against the ROM whose code played, 289 fights each way by the
same presses. With the hack's code none stuck and every HP was the same.
With the cartridge's the same held but for Cybeast Falzar's four (0x179, 0x17A,
0x17C, 0x17D), whom the cartridge has no picture of and the hack draws: the
two drift apart by their lag, and the fight goes on.

With Enemies and Chips apart, checked on 31 December 2026: 24 enemies left to
themselves kept the hack's HP and dice frame by frame with Enemies alone, and
the cartridge's with Chips alone. The ten charged shots were compared
with the whole hack's by picture, twelve frames each, with Crosses beside
neither, Enemies or Chips, and all 30 were the same.

The Navi chips were filmed on 1 January 2027, the first chip of each of the 17
Navis, with Enemies off beside the whole hack and with Chips off beside the
cartridge. DredJkr, CncrBbl and BugStyle were also compared over 30 frames
each, and once more in SF Red Joker and both versions as one.

The Crosses part was checked the same way: the ten forms and both Beast Outs
with Crosses alone and with all but Crosses, 11 cases each way in each version,
with the same play frame by frame. The faces were compared by pixel: all ten match the
patched ROMs' own in mGBA, in Beast Out too, in every mix with Sprites on, and
the cartridge's with Sprites off.

## Its saves

A hack's run, its core's states and its settings are kept in a folder of
its own in the data folder (`black-ace`), as none of the cartridge's fits
it. Its settings and controls begin as a copy of the player's
(`data_dir_hack`, `src/core/startup.c`). `rom/`, `launcher.ini` and the
choice of a BN6 stay in the data folder itself (`data_home`).

It does not go online (`build_hello`): its chips and battles are no other
player's.

## Not done

- With BN5 and BN4 beside it, 33 of 116 scenarios of its forms, looks, PET
  and title fail. BN5's Souls and the DS chips' Unite are not MegaMan's (its Navis
  have them [as allies](#its-navis-as-allies)), Falzar's
  Crosses are never listed, and its cards' counts, folder and HP differ.
- BN5 and BN4 beside it start and lay out a run, and little more has been
  played. Their songs take slots the hack fills, and a taken slot is passed
  over, so some would be silent.
- CncrBbl (chips 260 to 262) is DiveMan's chip with Cancer in his place, in both
  hacks: the same attack number (0x0D), and DiveMan's words still on it, "Snd
  giant wave acrs area 2pnl". So the wave is DiveMan's in the hack too.
- Its chips' prices, rewards and the difficulty are the engine's for BN6.
- What Libra, Gemini and Ophiuca give beyond their element is not said.
- A saves file made with the cartridge can be loaded into the hack's folder
  from SAVES. It is not checked for the ROM it was made with.
- The PET menu shows no HP, Zenny and BugFrags panel. Whether the hack has
  one was not looked into.

## Verify

`cmp` the cartridge against the patched ROM for the counts. In a wide
build, `--headless --rom FILE --scene emu --seed 3 --dev god,onehit` with
`CYBERWORLD_AUTOPILOT=1` and `CYBERWORLD_TEST_ROMS=partial` walks layers. `CROSSSELECT`'s rows on the PET's Forms screen spell the names
the note under them uses.
