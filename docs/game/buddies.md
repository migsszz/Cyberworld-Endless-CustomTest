---
type: Design
title: "Buddies: a Navi who fights beside MegaMan on a layer"
description: "On some layers a Navi joins MegaMan as he arrives and fights in the layer's battles by himself: who comes and when, what he does, and what keeps him from being an enemy turned round."
tags: [game, design, battle, navis]
generated: { by: claude-code/claude, at: 2027-01-02T15:00:00Z }
sources:
  - id: ask
    resource: "Player's request, 1 January 2027"
    title: "A stage modifier: a randomized Navi joins for the stage and fights in its battles"
  - id: code
    resource: "src/director/stage_buddy.c, src/online/buddy_field.c, src/online/buddy_brain.c"
    title: "As built"
  - id: dive
    resource: "docs/online/shared-dive.md"
    title: "Several MegaMen on one field"
---

# Summary

About one layer in four, from layer 2 on, a Navi waits for MegaMan. He
says who he is and fights beside him in every battle of that layer, its
guardian's too, then goes his own way at the exit.

| | |
| --- | --- |
| Who | BN6's five Navis, and with BN5 there its twelve; an add-on's Navis in its own art |
| When | by the layer's seed alone: a CONTINUE has the same one again |
| Not on | the first layer, dark layers, side layers, the Liberation mode, shared dives; a duel, a tournament, a Virus Battler, Real Operation and the Battle Lab are MegaMan's alone |
| His HP | what he has on a liberation's board of that act (about 300 on), whole again each battle |
| His Attack | 2 in act 1, one more an act, 5 at most |
| MegaMan deleted | the run is over, as alone: he is out too |
| Deleted | out for the rest of that battle, back in the next; the battle goes on |

# What he does

He lines up with the nearest enemy, holds B till his shot is charged and
lets go when one is in his row. Where MegaMan stands in the way he walks
round him. He steps off a panel about to be struck. He has the pace of a
person at the pad (a step about every 26 frames), uses no chips, and the
Custom screen stays MegaMan's alone.

The enemies aim at each of the two in turn, as they do at a shared dive's
crew. That is his other use: half of what comes goes to him. No enemy has
more HP for it. A layer with a buddy is meant to be a good one.

# Why he is no enemy turned round

An enemy's routines aim at side 0, walk side 1's panels and name their own
attacks' side throughout. Turned round, each Navi would be a port of its
own. BN6 already has room for several players on a side, and the shared
dive uses it. So a buddy is one of BN6's own players in a Navi's body, and
what is ours is a small brain that holds a pad for him. Whatever holds for
a player holds for him: hit, flinch, ice, holes, deletion.

# Limits

- His attacks are the buster's and its charged shot, whoever he is.
- His HP is not shown on the field.
- A field already full (six enemies and rocks) keeps all of its own and he
  sits that one out.
- A build with no room for custom Crosses' sprites has no buddies.

`--dev buddy=N` has Navi N (`MATE_*` in `liberation_board.h`) on every
layer that can have one.
