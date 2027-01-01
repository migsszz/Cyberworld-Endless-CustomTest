---
type: Design
title: "The Liberation mode"
description: "A run of nothing but Liberation Missions, chosen as a run is set up: Lan's HP as its base with shops, requests and the Navi Pull, a team of five the player sets and a bench he swaps from at any time."
tags: [game, liberation, mode, economy]
generated: { by: claude-code/claude, at: 2027-01-01T12:00:00Z }
---

# The Liberation mode

The player's call of 1 January 2027: Liberation as a mode of its own when
a run is started, with a hub to shop, take quests and pull for allies,
chips and NaviCust programs, a team of five as BN5 has it and a bench to
swap from at any time. NET in the run's setup offers it beside Short and
Endless, open from the first run (`RUN_LIBERATION`, `src/core/lib_mode.c`).
The dark layers of the other two nets are as they were.

Its loop: a mission's pay and finds buy pulls and shop goods, those make
the team and folder, and the team opens the next, harder board.

## A run

Missions are the dark layers of the endless net alone, one an act: layers
2, 5, 8, 11, 14, 17, then 21 on, each act's own Darkloid
(`lib_mission_depth`). MegaMan starts in Lan's HP and every board won
leads back to it. The other layers, forks, side nets, duels and town
events stay out, and the run's depth is no record. MegaMan's deletion ends
the run; what was recruited is the run's. The first six won, Beast Out
comes as it does past the Cybeast.

A board won pays two requests' zenny, 8 BugFrags, five HPMemory and the
act's ExpMemry (`lib_hub_mission_won`).

## The base

Lan's HP between two missions (`src/director/lib_hub.c`):

| Where | What |
|---|---|
| The lab's station | The Navi Pull, in place of the Battle Lab |
| The ring | A chip dealer (zenny) and a program vendor (BugFrags), new stock each mission |
| The board | The courier's Request BBS, three a visit |
| The pink pad | The next mission |

Sparring and the Virus Den are closed there. AsterLand and the town are
where they always are.

Five requests are the mode's own, none of them counted by an achievement:
Under Par, One-Turn Trio, All Home Safe, Panel Samples and Spare Orders
(`jobs.c`, `board_kinds`), beside Bring, Quick, Lock and Link, which a
board can answer too.

## The pull

One pull is zenny (three quarters of a request's pay, 300 at least) or 10
BugFrags. The screen (`src/director/lib_pull.c`) shows its chances before
the player pays.

| Pays | Ally | Chip | Program |
|---|---|---|---|
| Zenny | 30% | 50% | 20% |
| BugFrags | 30% | 25% | 45% |

- A run's first three are free, the first an ally for sure.
- An ally comes at least every fifth pull, and never the same one twice.
  With all of them here their share is the chips'.
- A chip is of a better tier than a layer's finds, its code leaned to the
  folder's; a program fits beside those held.
- The result comes from the run's seed and its count of pulls, so a
  CONTINUE does not turn it into another one.
- No real money is anywhere in it, and nothing is timed.

The allies are BN5's twelve Navis and BN6's five Cross Navis, those whose
ROM the player has. An ally brings his Cross or Soul as his fall as a
guardian would.

## The team

Five with MegaMan, from the first mission on. An ally joins the team while
it has a place and waits on the bench after. TEAM, in the Navi Log's place
in the PET (`src/director/lib_team_screen.c`), lists the places and the
bench: A takes a Navi up, A on another trades the two.

In the base a trade is the next board's team. On a board the bench's Navi
takes the panel of the one he relieves as the PET closes, and his move in
the phase is as the other left it, or had where he moved before he was benched (`src/director/liberation_seat.c`).
Each ally's HP is kept through the mission, on the bench as well, so a
trade heals nobody, and a deleted Navi's place stays empty until the next
one.

A board is generated for the team BN5 has at that stage, as on a dark
layer, and its par planned again with the five.

Checks: `tests/scenarios/liberation_mode.py`, and `tests/test_core.c`
(test_lib_mode, test_lib_jobs).
