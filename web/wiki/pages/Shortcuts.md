---
title: Shortcuts
summary: Shortcuts gives each button a GBA never had one job, so that a press opens the folder, the SubChips, the NaviCust, Options or the Data Capsule, or turns on fast forward or Battle tilt.
categories: Setup, Options
sources: docs/GUIDE.md, docs/game/shortcuts.md, docs/engine/stereo.md, src/core/shortcuts.c, src/core/padmap.c, src/core/keymap.c, src/director/shortcut_run.c
redirects: Quick_buttons, Hotkeys
image: shots/shortcuts-0310.png
caption: The Shortcuts screen, a controller's tab
infobox:
  Set in: [[Options]] › Game › Shortcuts
  Buttons: Those [[Controls]] leaves over, and any free key
  Jobs: Fast forward, Data Capsule, Folder, SubChip, NaviCust, Options, Battle tilt, or none
  Free from the start: X (Square on a PlayStation pad, Y on a Nintendo one) and a press of the left stick
  Kept in: `pad.ini`, `keys.ini`
  Since: {{v|0.31.0}}
---
**Shortcuts** are jobs for the buttons a controller has beyond the Game Boy Advance's ten. Each button takes one, so a press leads straight to the folder, or tilts the field in the middle of a battle, without a way through the [[PET]] or [[Options]].

## What a button can do

| Job | Where it works | What it does |
| --- | --- | --- |
| **Fast forward** | Where [[Fast_forward|it may run]] | On or off at a press, or the other way while held |
| **Data Capsule** | On a layer, in [[Lan's_HP]] and in town | Opens [[Data_Capsule|the capsule]] |
| **Folder** | On a layer, in Lan's HP and in town | Opens MegaMan's [[Folder|folder]] in BN6's editor |
| **SubChip** | The same | Opens BN6's SubChip page |
| **NaviCust** | The same | Opens the [[NaviCust]] |
| **Options** | Anywhere in the player's own run, in a battle too | Opens Options, and closes it again |
| **Battle tilt** | The same | Turns [[Display#Battle_tilt|Battle tilt]] on or off, where the system has it |
| **None** | | Nothing |

B on one of the PET's three pages leads back to the map, and so does the button that opened it. They open wherever Start would open the PET. In a chat, in a battle or on the PET itself the button gives BN6's error sound and nothing else. In the [[Net_Square]] Folder, SubChip, NaviCust, Options and Battle tilt do nothing, as the PET there is the visit's own.

![One press to the folder, and back](clips/shortcut-folder-0310.gif)

## The screen

It has a tab for the controller and one for the keyboard, with L and R between them. Each row is a button, what it does stands at the right, and Left and Right turn it. A change counts at once.

- Pressing a button or key puts the cursor on its row. A free key gets a row the first time it is pressed.
- A job takes four buttons at most.
- **START** (or a tap on START:DEFAULT) puts the shown device's shortcuts back as they came, after a Yes.

A button that belongs to one of the GBA's ten is not in the list. Where [[Controls#The_controls_screen]] gives the GBA a button that had a shortcut, the screen says so and the button leaves the list. One that Controls frees comes to it. Back paddles have a row on the controllers that report them.

## As it comes

| Device | Fast forward | Data Capsule | Free |
| --- | --- | --- | --- |
| Controller | Right trigger, a press of the right stick | Y (Triangle on a PlayStation pad, X on a Nintendo one) | X (Square, Y) and a press of the left stick |
| Keyboard | Tab, Space | I | Any other key, 1 to 5 listed from the start |
| [[New_3DS]] | ZR | Y | X |

The New 3DS has no Controls, as its buttons are its own, but it has this screen.

## The files

The shortcuts stand in `pad.ini` and `keys.ini` beside the GBA's buttons, as the lines `FAST`, `CAPSULE`, `FOLDER`, `SUBCHIP`, `NAVICUST`, `OPTIONS` and `TILT`, each with its buttons or none ([[Controls#The_files]]). A file from before {{v|0.31.0}} keeps the buttons it gave fast forward and the capsule.

## History

- {{v|0.31.0}}: Shortcuts. Fast forward and the Data Capsule came over from the controls screen.

## Gallery

![The KEYBOARD tab, T set to Folder](shots/shortcuts-keys-0310.png)
![Battle tilt turned on and off in a battle](clips/shortcut-tilt-0310.gif)
