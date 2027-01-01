---
type: ROM Map
title: "BN5's playable Navis in their own attacks"
description: "What Double Team DS gives each of its twelve Navis as the one played, and how the engine gives him the same in BN6's battles."
tags: [rom, bn5, navis]
generated: { by: claude-code/claude, at: 2027-01-01T18:10:00Z }
sources:
  - id: ds
    resource: "Mega Man Battle Network 5 Double Team DS (USA), A5TE, SHA-1 251ac54ed93e680a64b2fc51f2b806d6b768acfc"
    title: "The player's DS cartridge, its ARM9 read as it lies in RAM"
  - id: owner-own
    resource: "conversation"
    title: "The owner's calls of 1 January 2027: the games' own Navis use their own attacks, not a Soul's"
---

# BN5's playable Navis in their own attacks

Double Team DS lets its twelve Navis be played in its Liberation Missions, each by a player's AI of his own
and a charged attack that is no Soul's. ProtoMan's BN6 has itself
([A Navi of the games'](custom-crosses.md#a-navi-of-the-games)). The other eleven are
`src/emu/navi_powers5.c`.

## What each has

A charged shot's damage goes by Attack, 1 to 7, and its charge time by Charge, both BN5's own numbers; the times are read
from the player's cartridge (`BN5_CHARGE_TIMES`) at the power attack named.

| Navi | Power attack | Damage by Attack | What it does |
| --- | --- | --- | --- |
| GyroMan | `0x28` | 20, from the fourth 30 | His propeller's wind down the row. Over a hole B is his gatling, Attack + 1 at every foe |
| SearchMan | `0x3F` | 10, the last 15 | Five shots where his scope finds a foe: his Soul's gun, with these numbers |
| NapalmMan | `0x44`, B itself | 5, the last two 7 | A vulcan for as long as B is down; he has no charged shot |
| MagnetMan | `0x26` | 40, 50, 60 | A magnet that comes after a foe |
| Meddy | `0x3B` | 80, the last 100 | A capsule three panels ahead |
| Colonel | `0x46` | 50, 60, 70 | Screen Divide at the nearest foe |
| ShadowMan | `0x24` | 60, 80, 100 | A leap and a shuriken at a foe; B and back is his decoy |
| NumberMan | `0x3D` | 10, the last two 20 | A die three panels ahead, its damage times its eyes, as often each as BN5's table has it |
| TomahawkMan | `0x3C` | 60, the last two 80 | An axe that turns at the row's end or a foe, and back by another row |
| KnightMan | `0x10` | 80, 100, 120 | His ball all around him |
| ToadMan | `0x2E` | 100 | Under, and up before the first foe ahead to strike |

- **Chips held** charge for four, their damage doubled: NapalmMan's Fire, MagnetMan's Elec, TomahawkMan's Wood, ToadMan's
  Aqua, each his element and so his weakness too.
- **Shoes and armor**, from his row of the NaviStats: SuperArmor for MagnetMan, TomahawkMan and KnightMan; FloatShoes for
  GyroMan, MagnetMan and ShadowMan; AirShoes for the first two; an UnderShirt for TomahawkMan.

## In BN6's battles

What an attack throws is BN5's own object, already moved for the Navis met as bosses and for their chips. Colonel's,
ShadowMan's and KnightMan's whole attack is there as well. The others' frames are run from C: a short routine
stands at a free attack family and calls what the frame asks for, one call after another.

- His four power attacks are `0xDC` to `0xDF` of the Souls' grown table. Each entry is called by `mov lr, pc`, so it must
  return by `pop {pc}`: a `bx lr` leaves Thumb code.
- The battle's own NaviStats get them as the player is made, and his element at +0x10. BN6 takes that byte for
  MegaMan's palette as well (`0x08010092`), which is kept at his own.
- His animations `0x10` to `0x17` are where MegaMan's poses with a chip are, so the body has them again at
  `0x30` to `0x37`.

**TomahawkMan's axe** has no twin in BN6 and no moved copy. It is run from BN5's numbers (type `0xB4` of the third
kind, `0x021195B4`): four pixels a frame along the row, two and a half across. Its picture, sprite list 4's `0x29`, is
in no span of the prepared view and is read from the cartridge at `0x684000` (`BN5_DS_AXE`).

Where a part is missing, or a Navi's body cannot be worn, he fights in his Soul as before.
`tests/scenarios/base_navis.py` lets each of these go at a foe.
