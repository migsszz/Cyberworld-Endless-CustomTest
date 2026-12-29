---
type: Design
title: "Shortcuts"
description: "What the buttons the GBA never had do (`src/core/shortcuts.c`): Options' Shortcuts gives each one fast forward, the Data Capsule, the folder, the SubChips, the NaviCust, Options or Battle tilt. The screen, how a press reaches a page of BN6's PET and comes back, and why it stands apart from Controls."
tags: [game, pet, ui, controls]
generated: { by: claude-code/claude-opus-5-6, at: 2026-12-29T15:37:24Z }
sources:
  - resource: src/core/shortcuts.c
  - resource: src/core/shortcuts_draw.c
  - resource: src/core/padmap.c
  - resource: src/core/keymap.c
  - resource: src/director/shortcut_run.c
  - id: retroarch
    resource: "https://docs.libretro.com/guides/input-and-controls/"
    title: "RetroArch's guide to input and controls, read on 2026-12-29"
  - id: dolphin
    resource: "https://dolphin-emu.org/docs/guides/configuring-controllers/"
    title: "Dolphin's guide to configuring controllers, read on 2026-12-29"
  - id: dq7
    resource: "https://www.shacknews.com/article/147862/set-shortcut-guide-dragon-quest-7-reimagined"
    title: "Shacknews on Dragon Quest VII Reimagined's shortcuts, read on 2026-12-29"
  - id: sony
    resource: "https://helpguide.sony.net/ilc/2020/v1/en/contents/TP1000153434.html"
    title: "Sony ILCE-7C help guide: Custom Key, read on 2026-12-29"
  - id: fujifilm
    resource: "https://fujifilm-dsc.com/en/manual/x-t50/shortcuts/function_buttons/"
    title: "Fujifilm X-T50 manual: the function buttons, read on 2026-12-29"
---

# Shortcuts

A controller has more buttons than a GBA. **Options › Game › Shortcuts**
lists the ones the GBA's ten leave over, and each takes one job. The owner
asked for it on 29 December 2026: players want to flick Battle tilt on and
off in the middle of a battle, or get to their folder without going
through the PET.

## What a button can do

| | Where it works | What it does |
| --- | --- | --- |
| None | | nothing |
| Fast forward | [where it may run](../engine/emulation/fast-forward.md) | on or off at a press, or the other way while held |
| Data Capsule | on the map, at home | opens [the capsule](data-capsule.md) |
| Folder | on the map, at home | MegaMan's folder in BN6's editor |
| SubChip | on the map, at home | BN6's SubChip page |
| NaviCust | on the map, at home | BN6's NaviCust |
| Options | anywhere in your own run, a battle too | opens Options, and closes it again |
| Battle tilt | anywhere in your own run, a battle too | on or off, where the screen [has it](../engine/stereo.md#battle-tilt-on-a-single-screen) |

As the game comes, fast forward is on the right trigger and the right
stick's press, and the capsule on the top face button. On a keyboard they
are on Tab, Space and I. The five below the capsule are on nothing until the
player says so. The left face button (X on Xbox's, Square on
PlayStation's, Y on Nintendo's) and the left stick's press have no job at
first.

The Library was left out. Nothing in it is needed at a moment's notice, and
it is one press further in the PET. The layer map already has a button of
its own, SELECT.

## The screen

A tab for the controller, and one for the keyboard where there can be one,
L and R between them. A row is a button. What it does stands at the right
between the PET's small arrows, and the box below says what that is.

- **Left and Right** turn it, as they turn a line of Options. A or a tap
  gives the next.
- **Pressing a button finds it.** The cursor goes to its row, on its
  device's tab. A free key gets a row the first time it is pressed, so the
  list holds the keys that do something and 1 to 5, not a whole keyboard.
- **It counts at once**, in `pad.ini` or `keys.ini`. Controls asks for the
  new A before it keeps a map, since a bad one could lock a player out. No
  choice here can: a button of the GBA's never stands in this list.
- **START** puts the tab's device back as it came, after a Yes.

A pad's buttons come from SDL's mapping for it, so a pad without a stick's
press shows no row for one. The guide button is the system's and has none.
Back paddles have a row on the pads that report them. A function takes four
buttons at most, and the turn passes over a full one.

The 3DS has no Controls, whose buttons are the console's own. It has this
screen, with X free, the capsule on Y and fast forward on ZR.

## The way to a page

BN6 has one road to its folder: START, ChipFolder, Edit. The shortcut goes
that road for the player and nobody sees it. The picture darkens over 8
frames, the engine presses START and A while the frames run through at up
to 24 a refresh, and the page comes up out of the dark. B on the page, or
the same button again, leads back to the map the same way. The page is
BN6's own, with everything it does.

Measured in BN6's frames: 89 to the folder, 36 to the SubChips, 85 to the
NaviCust, 50 to 91 back. A way that takes more than 600 frames gives the
player the game as it stands.

It goes wherever START would open the PET with MegaMan or Lan free. In a
chat, on the PET itself or in a battle the button gives BN6's error sound
and nothing else. On a visit online the five do nothing at all: the PET
there is the visit's own. What the player held as the page came is kept from
it until let go. The NaviCust asks "Quit programming and return to menu?"
as it always does, and Yes leads to the map.

Battle tilt leans the field over in 10 frames, where it had jumped. On the
map, where nothing shows it, the capsule says ON or OFF. Options waits over
whatever runs, as it does from the PET.

## Why it stands apart from Controls

The first version put the five on Controls as rows under the GBA's
buttons, beside FAST and CAPSULE. The owner turned it down: "you are now
bloating the key assignment there and the key assignment is normally a map
from GBA buttons to something else. And now we are introducing shortcuts.
And mixing that into the same view doesn't feel right."

Others keep the two apart as well:

- RetroArch sets its hotkeys under Settings › Input › Hotkeys, away from
  the pad's binds, and offers a controller's extra buttons "as freely
  configurable hotkeys" ([RetroArch][retroarch]).
- Dolphin has its hotkeys "only found under Options > Hotkey Settings"
  ([Dolphin][dolphin]).
- Where only a few buttons are free, the button comes first and its job
  second. Dragon Quest VII Reimagined lets the player "assign limited
  functions to the left, right, and up buttons on the d-pad"
  ([Shacknews][dq7]). Sony's and Fujifilm's cameras list their custom
  buttons, each with a function or none ([Sony][sony],
  [Fujifilm][fujifilm]).

A list of functions, each asking for a button, is the better fit for many
functions on a keyboard. Here it is the other way round: a handheld has two
to six buttons left, and what a player asks is "what can X do?". So the
button is the row. FAST and CAPSULE moved here with the rest, and Controls
is the GBA's ten and nothing else.

One thing crosses over. Where Controls gives the GBA a button that had a
shortcut, it says so: "Taken from Fast forward, which keeps RS". The button
then leaves this list, and one that Controls frees comes to it.

## Checked

`tests/scenarios/shortcuts.py` goes to each page and back, tries every
place that refuses, turns the tilt in a battle and works the screen with a
pad and a keyboard over a restart. `test_padmap_shortcuts` in
`tests/test_core.c` holds the map's rules. Not yet tried: a real handheld,
and the 3DS's own list.

[retroarch]: https://docs.libretro.com/guides/input-and-controls/
[dolphin]: https://dolphin-emu.org/docs/guides/configuring-controllers/
[dq7]: https://www.shacknews.com/article/147862/set-shortcut-guide-dragon-quest-7-reimagined
[sony]: https://helpguide.sony.net/ilc/2020/v1/en/contents/TP1000153434.html
[fujifilm]: https://fujifilm-dsc.com/en/manual/x-t50/shortcuts/function_buttons/
