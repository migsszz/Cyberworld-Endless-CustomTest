---
type: Engine Mechanism
title: "One frame laid out for two screens"
description: "How BN6's chip window goes to the second screen as BN6 draws it: the frame's video memory copied, the window taken off BG3 and OAM and the picture drawn again by mGBA's renderer, the window drawn from the same copy where it changed, and what that costs the New 3DS (a frame's one GBA picture kept to one, 6% less than BN6's own layout)."
tags: [engine, emulation]
generated: { by: claude-code/claude-opus-5-6, at: 2026-12-27T22:18:57Z }
---

# One frame laid out for two screens

With Options' [Chip select](../second-screen.md#the-chip-window-below)
at 2nd screen, BN6's Custom screen window stands there and the game's own
screen keeps the whole field. BN6 draws both on one: the window
is its BG3 with the sprites of priority 1 on it. So the engine lays the
frame's picture out again, for two screens, and the battle runs on as it
always does. Nothing is written into the game's memory for it: a replay, a
checkpoint and a [NetBattle](../../online/link.md) run as they would with
the window where BN6 has it.

## How

`custom_below_frame` (`src/emu/custom_below.c`) is a step after the core's
frame (`EMU_STEP_PICTURE`), before anything reads the picture:

1. `emu_redraw_take` (`src/emu/emu_redraw.c`) copies what a picture is
   made of: VRAM, OAM, the palette, the display's registers, 98 KB.
2. In the copy the window is taken off BG3's map, MegaMan's HP moved to
   the picture's left as SELECT has it, and the sprites on the window
   hidden. What tells them apart is in [the address map](../../rom/battle.md)
   (The Custom screen's window).
3. `emu_redraw_show` puts the picture the copy makes in the place of the
   core's. `emu_video` gives it, drawn by a second software renderer of
   mGBA's when it is first asked for: a frame nobody shows costs none.
4. The window's own map and sprites are kept beside the copy
   (`custom_below_window`), and the second screen's panel
   (`src/second/second_chips.c`) draws them itself at its own scale
   (`gba_piece_draw`, `src/gfx/gba_layers.c`).

Whatever works the picture's depth out of the memory under it (the
[stereo and voxel views](../stereo.md), the HUD's lines) reads
`emu_shown_memory` and `emu_shown_bytes`, which give the copy while its
picture is shown and the core's own otherwise.

The picture is BN6's to the pixel. Six battles were played twice, with the
window where BN6 has it and below, and compared frame by frame, with the
core on its own thread and without: the chips with L's, R's and SELECT's
views, CROSSSELECT, Beast Out, two Souls' UNITE and a Program Advance.

- In the 1,889 frames with the window below, its 120 x 160 pixels on the
  second screen equal the window's in BN6's picture, and the field right
  of it equals the same frame's.
- In the 997 frames around them with no window, the whole picture does.
- Two things differ, by design. L's and R's text boxes, which BN6 lays
  over the window, stay whole on the game's screen. And as Beast Out
  shakes the window, the one column of field its edge had covered shows.

## Within the 3DS's budget

A New 3DS's frame holds one picture of the GBA's and no second
([The core on its own thread](thread.md): the video thread takes its time
from the main thread, on the same core). So the option may not cost one:

- **One picture a frame.** While the last frame was the Custom screen's,
  the next runs without the core's picture (`custom_below_how`,
  `EMU_FRAME_COVERED`), and the one drawn from the copy is the frame's
  only one. That holds for each of its frames, the ones with no window
  included (it slides in, SELECT hides it): they are drawn from the copy
  unchanged. The state's `corepicture` says `covered` for such a frame.
- **The window by its pieces.** It is not a second picture: its tiles and
  sprites alone are laid into the second screen's memory. A sum for each
  band of 8 rows (`gba_piece_sums`: the cells, tiles, sprites and the
  palette banks that band uses) says which bands changed, and those are
  drawn. The battlefield's cycling colours are in no bank of the
  window's, so a window at rest costs its sums.
- **Colours once.** The renderer works a colour out four ways as it is
  written, so only the changed ones are.
- **Never two frames in a row.** The bottom screen is not redrawn on the
  frame after a redraw (`present3ds_bottom_free`): citro3d's
  `C3D_FrameSync` waits for both screens' refresh, and a second transfer
  right behind the first lost a frame. While the window slides or the
  cursor moves it is drawn every other frame; the game's screen keeps
  every one.

Counted by callgrind on a computer with the core on its own thread and
the second screen at 320 x 240 as the 3DS draws it: instructions a frame
of an open Custom screen on the 3DS's main core, the main thread's and the
video thread's together.

| | On the main screen, as BN6 has it | On the second, as first written | On the second, now |
| --- | ---: | ---: | ---: |
| 3D off | 3,976 K | 6,870 K | 3,736 K |
| 3D on | 4,951 K | - | 4,589 K |
| of it the second screen's own work, the cursor moving | 42.7 K | - | 34.7 K |
| ... at rest | 10.8 K | - | 14.6 K |

(27 December 2026. The bottom screen's other panels cost what they did, a
draw of each within 1% at 320 x 240.) These are instructions counted on
another processor, not a New 3DS's milliseconds: they say the option asks
no more of the frame than BN6's own layout does. The device's own times
are the [frame log](../../devtools/frame-log.md)'s.

It takes [heap](3ds-memory.md) only once the option is on and a Custom
screen has been up: 101 KB for the copy and the window's parts, 31 KB for
the renderer.

The PSP's gpSP has no such renderer and no second screen: nothing is drawn
again there.

## Checking it on a computer

`CYBERWORLD_EMU_THREAD=1` runs the core on its own thread, as the 3DS
does. `CYBERWORLD_SECOND_KEPT=1` draws the second screen as the 3DS does:
at its pace, into the same memory each time, so `--second-shot` shows what
a redraw left standing.
`tests/scenarios/second_chips.py`'s `as-the-3ds-runs-it` runs with both
and holds the three rules: `corepicture=covered`, a window at rest not
drawn again (`secondstill`), and `drawwaits=0` ([Scenarios](../../devtools/scenarios.md)).
With the core drawing its picture as well, or the window redrawn whether
it moved or not, it fails.
