---
type: Engine Mechanism
title: "The second screen: sizes, larger layouts and the chip window below"
description: "How the PET beside the game fits every second display, from the 3DS's 320 x 240 to the AYN Thor's 413 x 360, the Retroid Pocket Duo's 426 x 320 and larger: the picture's size, what a larger one adds to each panel, and Options' Chip select, which puts BN6's chip window there to tap or to pick with the buttons."
tags: [engine, ui]
generated: { by: claude-code/claude-opus-5-6, at: 2026-12-27T22:30:00Z }
---

# The second screen: sizes, larger layouts and the chip window below

The second screen is the PET beside the game: the New 3DS's bottom screen
and an Android handheld's second display ([its rules](../design/second-screen.md),
[its code](../code/screens.md), [what it reads](../rom/pet-and-second-screen.md),
[Android's side](../../android/README.md#the-second-screen)). This page has
what follows from the display's size, and the one thing a player can move
there.

## The picture's size

A panel is drawn into memory at a size of its own and shown at a whole
scale, so its letters stay crisp. `platform_second_fit`
(`src/core/platform_second.h`) takes the largest scale that still leaves a
panel's larger layout its room, else the 3DS's 320 x 240:

| Display | Picture | Shown at | Layout |
| --- | --- | --- | --- |
| New 3DS, 320 x 240 | 320 x 240 | 1x | the 3DS's |
| 640 x 480 | 320 x 240 | 2x | the 3DS's |
| 800 x 480 | 400 x 240 | 2x | the 3DS's, wider |
| AYN Thor, 1240 x 1080 | 413 x 360 | 3x | larger |
| Retroid Pocket Duo, 1280 x 960 | 426 x 320 | 3x | larger |
| 960 x 720 | 480 x 360 | 2x | larger |
| 1024 x 768 | 512 x 384 | 2x | larger |
| 1280 x 720 and 1920 x 1080 | 640 x 360 | 2x, 3x | larger |
| 1080 pixels wide, held upright | 360 wide | 3x | larger, one part under another |

`second_large` says which layout a panel's body gets: the larger from
340 x 250 on. Nothing asks which handheld it is.

## A larger display

The panels were laid out for the 3DS, and a Thor's or a Duo's lower half
stood empty. On a larger display:

- **What was there is larger.** A chip's picture and a face three times
  the original's size, a program's shape and the folder's icons twice, the
  chip's name and power with them.
- **What the 3DS leaves out has its place.** All of it is something the
  player could look up already. The most useful stands highest, and a part
  there is no room for is left out whole, never cut short.
- **Places stand still.** A block keeps its height from one chip or
  program to the next, so nothing under it moves with the cursor.

| Panel | A larger display adds |
| --- | --- |
| Battle, the Custom screen | The picks by name; MegaMan's buster while there is no more to say; what he knows of the guardian, or the request held |
| Battle, the fight | His next chip as the large card, his hand under it (a Program Advance, which BN6 has no picture of, by its icon); a guardian's face and title under his HP |
| Layer map | Floor steps up to 16 pixels, marks twice as large, the next step and the request held under it |
| Home | The next step and the request beside his face, all the ways, the run so far or the Library's games as they fill |
| Folder | Its thirty chips in three rows of ten (eight to a row held upright) |
| NaviCustomizer | The shape at 16 pixels a cell, the board's programs whatever the cursor is on |
| Library | The copies beside the picture, each game's count as a bar |
| Shop and traders | What the run holds beside the entry, and what it would join: the folder, or the board; beside a trader, the Library as it fills |
| Status, Forms | The board's programs by colour; the Cross's Navi by face |
| The Net Square's palette | MegaMan's poses at twice their size where the buttons hold them |

Each enemy's slot has a line under his name for how much of his HP is
left, and a turn fought with no chips says so where the hand would stand,
on every display.

The fight's page stays until the next Custom screen is there to tell of,
so no other card shows for a frame between the two. The picks' empty
places go as OK is pressed.

The title's PET stays up while SAVES and Options are open from it, where
SAVES left the display black. While BN6's PET menu is open the home dims
under ACCESSING, whose band stands at a larger home's foot, clear of the
words.

## The chip window below

Options' Display has **Chip select** where a second screen is there
([The player's guide](../GUIDE.md#the-chip-window-on-the-second-screen)):
**Main screen**, as it comes, or **2nd screen** (`chip_select = second`).
A player asked for it, for a Thor. At the second, BN6's Custom screen
window stands on the second screen and the first keeps the whole field, as
SELECT shows it, with MegaMan's HP and the foes' names.

It is a choice of the player's and off as it comes. The companion follows
the first screen in everything else and starts no selection of its own.

- **It is BN6's window**, its pixels the game's own
  ([One frame laid out for two screens](emulation/redraw.md)), at the
  largest whole scale that leaves the PET's column its room: twice their
  size on the Thor and the Duo, their own on the 3DS. It opens, slides and
  shakes as it always does, and it comes and goes in the battle's panel.
- **The column beside it says what the window does not**: the chip's
  text; what a Cross, Beast Out, UNITE or a Soul's button does; the picks
  by name; MegaMan's state; the foes with their HP. The window has the
  name, the code and the power itself.
- **Every button works as before**, SELECT's look at the field too.

A finger works beside them (`src/emu/custom_touch.c`):

| The finger | Does |
| --- | --- |
| Taps a chip, OK, the emblem, SHUFFLE, the Trash Chute, Arm Change, a capsule | BN6's cursor goes there and takes it |
| Taps a chip that is picked, in the hand or among the picks | Gives it back with those picked after it, as B would one by one |
| Taps the empty picks after a Cross was chosen | Gives the Cross back |
| Taps the tab under the chip's picture, then a row | Opens CROSSSELECT, takes that Cross |
| Rests longer than half a second, or slides along the hand | The cursor follows it, and nothing is taken |

It drives BN6 by keys alone. The cursor walks the shortest way the
window's own elements name ([the address map](../rom/battle.md), The
Custom screen's cursor), each key held for the two frames BN6 needs, so a
replay holds a tap as the presses it was. A key the player presses ends
what the finger was at. UP is never part of a way, as from the top row it
opens CROSSSELECT.

With no second screen there, the setting is kept and does nothing, and
Options has no line for it: a Thor played with its lower screen off has
the window where BN6 has it.

What it costs a New 3DS, less than BN6's own layout, is in
[One frame laid out for two screens](emulation/redraw.md#within-the-3dss-budget).

## Looking at it on a computer

`--second-size WxH` says a second screen is there and how large its
picture is, `--second-shot FRAME:PATH` saves it, and `--chip-select
second` puts the chip window on it
([Headless shots](../devtools/headless-shot.md)). `stap X Y` taps it and
`sfinger X Y N` holds a finger there ([Scenarios](../devtools/scenarios.md)).
`tests/scenarios/second_chips.py` plays all of the above at the Thor's
size and the 3DS's.
