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
act's ExpMemry (`lib_hub_mission_won`). Back at the base MegaMan's HP is
full again (`home_recover`, a player's report: it had been an act
guardian's alone), as the allies' is on the next board.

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
ROM the player has, and the player's own characters. An ally brings his
Cross or Soul as his fall as a guardian would.

### Your own characters

Every mod set to Character on the Mods page is one more ally, but for him
who dives himself (`custom_mate.c`). A run recruits fifteen at most
(`LIB_CUSTOMS`) and keeps each by his number. He fights as himself: his
sprite, his charged attack and his held chips, on the HP of BN6's Cross
Navis, in no form and giving none. His command goes by his charged attack,
fixed as he is recruited:

| Charged attack | Command |
|---|---|
| MegaMan's shot | LongSwrd |
| A sword | WideSwrd |
| Shooting Buster | Napalm |
| Hell's Rolling | ScrenDiv |
| Bubbler | MagnetBarrier |
| A poison wave | TomahawkSwing |
| [Of a mod's own](../meta/custom-crosses.md): one that flies down the row | TomahawkSwing |
| ... that finds a foe | SearchMan's |
| ... down a column | WideSwrd |
| ... an arm's or a ride's | LongSwrd |
| ... of flames | Napalm |
| ... that steps up to a foe | ScrenDiv |

With his file gone he keeps his place on the board, and MegaMan stands in.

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

### Their own bodies

A teammate fights as himself (the player's call, 1 January 2027: BN5 has
its Navis playable), here and on the other nets' dark layers alike
(`lib_body.c`, `src/emu/navi_body.c`). His powers are his own
([BN5's](../../rom/bn5-navis-played.md)), a Soul's or Cross's only where he
cannot be given them, and his HP his own. Such a form is on with TURN 1 START! and nothing of the crossing shown or heard,
and a hit of his weakness, which hurts as ever, leaves it on
(`src/emu/form_kept.c`; a player's reports of 1 January 2027: the Cross's
own animation played, and the charged shot went back to MegaMan's). His
emotion window is his game's: BN5's twelve have one as he is, one in Full
Synchro and one worried, BN6's five the first two
([their places](../../rom/bn5-ds.md#the-navis-emotion-windows)).

On SF Black Ace and SF Red Joker (the player's call, 1 January 2027: their
moves are BN6's Navis' alone, which is all the hacks rewrote) TaurusFire
has Taurus's form, WolfWoods Wolf's and JackCorvus Corvus's, whichever
list of Crosses is the player's; ElecMan and ChargeMan, whom neither hack
touches, keep BN6's own. BN5's twelve keep BN5's Souls' moves: the Souls'
form is lent them for the battle and the hack's own Cross given back after
([In the hacks](../../rom/rom-hacks.md#its-navis-as-allies)).

### Commands

With the command window open, the board outlines every panel the command
under the cursor does something to, on every net's boards: those its
battle frees, NumberCheck's items and traps, the unit SneakAttack strikes,
the teammates LifeMelody or MagnetBarrier is for (`lib_menu_hits`; the
player's call, 1 January 2027, where BN5 outlines the faced panel alone).
A command that cannot be taken shows none.

Two of the seventeen have no command that frees panels. KnightMan's
StoneBody always works: he and the Navis beside him take no harm on the
board. Meddy has none, since BN5's TwinLiberation is not traced. Both
still have Liberation and Pass.

A board is generated for the team BN5 has at that stage, as on a dark
layer, and its par planned again with the five.

Checks: `tests/scenarios/liberation_mode.py`, and `tests/test_core.c`
(test_lib_mode, test_lib_jobs).
