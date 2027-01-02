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
| Who | BN6's five Navis, with BN5 there its twelve, an add-on's Navis in its own art, and [the player's own characters and encounters](meta/custom-crosses.md) set to Buddy, but for the one who dives; each as likely as the next |
| When | by the layer's seed alone: a CONTINUE has the same one again |
| Not on | the first layer, dark layers, side layers, the Liberation mode, shared dives; a duel, a tournament, a Virus Battler, Real Operation, the Battle Lab and a fight with one of the player's characters for its enemy are MegaMan's alone. The week's net has the games' Navis only |
| His HP | what he has on a liberation's board of that act (about 300 on), whole again each battle |
| His Attack | 2 in act 1, one more an act, 5 at most |
| MegaMan deleted | the run is over, as alone: he is out too |
| Deleted | out for the rest of that battle, back in the next; the battle goes on |

# What he does

One of the games' lines up with the nearest enemy, holds B till his shot is charged and
lets go when one is in his row. Where MegaMan stands in the way he walks
round him. He steps off a panel about to be struck. He has the pace of a
person at the pad (a step about every 26 frames), uses no chips, and the
Custom screen stays MegaMan's alone.

**One of the player's own characters has all his mod's kit**, the player's call of
2 January 2027: his buster and charged attack, his shield, combo, special and held chips, what his mod has
built in, and the chips he fights with [as an enemy](meta/custom-crosses.md#met-in-a-run),
two kinds in acts 1 and 2, four in 3 and 4, six from act 5. Attack by attack he
is held to what a Navi deals, as there, and he never takes a panel. His HP is a Cross Navi's.
An [encounter](meta/custom-crosses.md#encounters) has his own moves for the version of the act.

**His HP is under him**, in the numbers BN6 has under an enemy, orange as he is hit. The chip he holds, its name and
the sparks of a charge are not shown: they are the player's own to read, and two sets of them cover the field.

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

- A Navi of the games' has the buster and its charged shot alone.
- An ally of a [liberation](liberation/overview.md) is the player's to fight with, so he keeps
  the sparks and the chip's icon, his HP up left where MegaMan's is.
- A field already full (six enemies and rocks) keeps all of its own and he
  sits that one out.
- A build with no room for custom Crosses' sprites has no buddies.

`--dev buddy=N` has Navi N (`MATE_*` in `liberation_board.h`) on every
layer that can have one, and N past 100 the player's own, 101 the first.
