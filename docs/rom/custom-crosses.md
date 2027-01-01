---
type: ROM Map
title: "Custom Crosses in BN6's engine"
description: "How a Hub OS character is made into a BN6 MegaMan sprite and stands on the form of one of the ROM's own Crosses that CROSSSELECT does not list (`src/emu/crossmod_install.c`): the tables written, the hooks, what is put back, and the room past the cartridge."
tags: [rom, bn6, crosses, hooks, free-space]
generated: { by: claude-code/claude, at: 2026-12-31T21:00:00Z }
sources:
  - id: gregar
    resource: "Mega Man Battle Network 6: Cybeast Gregar (USA), BR5E, SHA-1 89fe0bac4fd3d2ab1d2ca35e87ef8b1294a84cd6"
    title: "The forms' tables and code, the same in SF Black Ace and SF Red Joker"
---

# Custom Crosses in BN6's engine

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
lie past the cartridge's end, in `CROSSMOD_ROOM` (512 KB) after the free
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
Where BN4's chips are not in, the Cross has MegaMan's shot. A script's own
damage an Attack for that shot is put in by a hook at `0x08011A9E`, the
power attack 1 (`0x08011A7E`) having just set BN6's 10. The form's Buster
bonus is not in a charged shot's damage, nor in Bass's.

## The hooks

`src/emu/bn6_crossmod.h` names each address and the bytes it expects; with
one that differs nothing is installed. They give his sprite for his
number, answer for his form where BN6 asks "is this SlashCross", play his
own slash, keep a summon or a button of the form he stands on away, and
count his chip bonus.

On gpSP, whose copy of a ROM has to be a power of two in size, that room is
absent. Online the party's copy of the ROM is the cartridge's again
(`crossmod_strip`), so both sides stay alike.
