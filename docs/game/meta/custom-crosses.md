---
type: Design
title: "Custom Crosses"
description: "The player's own Crosses, made as the game starts from Hub OS player characters of theirs: up to five on at once from Options' Add-ons page, added past the ten and taking none of theirs, brought from the setup or given by a Navi with no Cross of his own; what a character becomes, and what of it is not carried over."
tags: [game, meta, crosses, add-ons]
generated: { by: claude-code/claude, at: 2026-12-31T21:00:00Z }
sources:
  - id: owner
    resource: "conversation"
    title: "The owner's calls of 31 December 2026: a Cross, not a Soul; the same on every BN6 and hack; in Add-ons with a folder of the player's choice; replacing none; earned in a run or set at its start; several at once"
  - id: owner-charges
    resource: "conversation"
    title: "The owner's call of 31 December 2026: the custom Crosses use their mods' own charged attacks"
  - id: hub-os
    resource: "https://github.com/Hub-OS/Hub-OS"
    title: "The player packages: package.toml, entry.lua, .animation files and their pictures"
---

# Custom Crosses

A player character made for Hub OS (a .zip, or its folder) becomes a Cross
of MegaMan's. Nothing of one ships with the game: its files are the
player's, read as the core starts, on Gregar's cartridge and
[its hacks](../../rom/rom-hacks.md) alike.

## Where they come from

Options' Add-ons page has a **Custom Crosses** line, the folder (A chooses
it, a phone copies what it finds in among the ROMs), and under it each
character found, on or off. Characters in a `Crosses` folder among the
ROMs, or dropped on the ROMs screen, are found without choosing. A folder
just chosen turns its characters on. Up to **five** are on at once, the
rows CROSSSELECT has. A change plays from the next start.

The folder and the five are lines in `crosses.txt` beside `settings.ini`.
Each keeps its place there while it is on, as a run holds a Cross by its
place: turn one off and another on, and a run that held the first holds
the second. With its file gone, the run no longer lists it.

## In a run

- **They are added.** The ten are all there still, to win and to wear;
  the [forms screen](forms-screen.md) lists the player's own after them
  and has any five in CROSSSELECT.
- **Brought:** the setup's Power row offers each, with nothing to open
  first, in a CROSS run.
- **Earned:** in a CROSS run a Navi with no Cross of his own (BN5's and
  BN4's) gives one the run lacks before he gives any other. A Navi who has
  a Cross gives his own, as ever. The week's net gives none, as every
  diver has the same one.

## What a character becomes

| Its battle pictures | The Cross |
| --- | --- |
| have a state named for a saber, sword or slash | charged shot a sword's slash in its own pictures, Sword chips +50 |
| have none | the charged shot its script names (below), Buster +1 |

Either is weak to Breaker, as a Cross without an element would be weak to
nothing. Two kinds and one weakness keep it level with the ten, whatever
its author gave it: a variety, not a power. Its battle pictures, its
portrait on CROSSSELECT's row and its emotion window are its own. Beast
Out is Gregar's, or a hack's own final form.

**Its own charged attack** is BN6's own of the same one, found by the words
of its script, which is read and never run. BN6 has each of them, in
Gregar as in its hacks, so none needs another ROM but Bubbler, BN4's:

| Its script | In the Cross |
| --- | --- |
| a saber or sword (Zero's charged saber: 60 and 20 an Attack, two panels deep) | SlashCross's slash, the same numbers and panels, in its own pictures |
| the Triple Buster card (Bass, gold, the form he starts in) | Shooting Buster, 5 an Attack a shot |
| the Hell's Rolling card | Hell's Rolling, 10 an Attack |
| its own cannon and sword for a held chip (DiVE) | A held 50 frames: a Null chip a cannon's burst, 80 and 10 an Attack; a Sword chip a LifeSword swung twice, 50 and 15 each |
| the Bubbler card (AquaBug) | BN4's Bubbler, 20 and 10 an Attack, bursting one panel behind; held 65 frames, 5 fewer a Charge |
| MegaMan's `Buster.new` | MegaMan's charged shot, at its own damage an Attack (Hub Style's 16; 20 at most) |
| anything else | MegaMan's charged shot |

What a script gives one of its forms is not his: Hub Style's held chips are
his DiVE form's, which he cannot change into here. One called only MegaMan
goes by its long name (DarkMegaMan).

A character with a saber has one charge, its saber: Zero's plain charged
shot gives way to it, as BN6 has one button for both. Bass keeps the form
he starts in, so his silver one's attack is not there, nor DiVE's for a
held Wind chip, which is another mod's.

**Not carried over:** its Lua, so no attack BN6 has none like, HP, chip
limits, form changes or sounds. It needs pictures drawn to BN6's size; one
too large is refused, and its line says so.

**Where not:** online, where every machine plays the ROM's own; and in the
builds with no room past the cartridge (gpSP's, the PSP's among them).

How it is done: [Custom Crosses in BN6's engine](../../rom/custom-crosses.md).
`tests/scenarios/custom_crosses.py` plays five made-up ones.
