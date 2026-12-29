---
title: Accessibility
summary: Options' Accessibility page sets how hard and how fast a player's own runs play, from damage and healing prices to a slower fight, and gives the picture a colour filter, softer flashes and no shaking.
categories: Setup, Options
sources: docs/GUIDE.md, docs/game/accessibility.md, docs/game/economy/subchips.md, docs/engine/lcd.md, src/core/assist.c, src/core/options_assist_text.c, src/director/assist_run.c
redirects: Assist, Difficulty_options, Colour_filter, Colour-blind_filter
hatnote: For the difficulty a run is started on, see [[Threat]]. For the helpers of a run's setup, see [[Unlocks#Helpers]].
image: shots/ui-access.png
caption: The Accessibility page, the tab ACCESS in Options
infobox:
  Set in: [[Options]] › Access
  Single player: Damage taken, Damage dealt, HP after battle, After a defeat, Healing prices, Random battles, Battle speed
  Everywhere: Colour filter, Filter strength, Flashes, Shaking
  As it comes: As the game was designed
  A run with it: Counts for everything
  Since: {{v|0.31.0}}
---
**Accessibility** is the third page of [[Options]], under the tab **ACCESS**. Seven of its lines set how hard and how fast the player's own runs play. The others change the picture alone. Every line starts as the game was designed, can be turned at any time, in the middle of a run too, and counts from the next frame on.

## The lines

| Line | Choices, the first as it comes | `settings.ini` |
| --- | --- | --- |
| **Damage taken** | 100%, 75%, 50%, 25%, None | `damage_taken = 100` to `0` |
| **Damage dealt** | 100%, 150%, 200%, 300% | `damage_dealt` |
| **HP after battle** | As it is, Full | `hp_after_battle = kept` or `full` |
| **After a defeat** | Run ends, Last save | `after_defeat = run_ends` or `last_save` |
| **Healing prices** | Rising, Flat | `healing_prices = rising` or `flat` |
| **Random battles** | All, Half, None | `random_battles = all`, `half` or `none` |
| **Battle speed** | 100%, 90%, 80%, 70%, 60% | `battle_speed` |
| **Colour filter** | Off, Protan, Deutan, Tritan | `colour_filter = off`, `protan`, `deutan` or `tritan` |
| **Filter strength** | 100%, 75%, 50%, 25%. Shown while a filter is on | `colour_filter_strength` |
| **Flashes** | Full, Soft | `flashes = full` or `soft` |
| **Shaking** | Full, Off | `shaking = full` or `off` |

**START** (or a tap on START:DEFAULT) puts the page back as it came, after a Yes.

![The lines turned one after another](clips/access-0310.gif)

## In a run

**Damage taken** is what a hit costs MegaMan. Poison and the drain of a [[NaviCust]] bug count as well. On None he still flinches, and a hit still counts in [[Rival|ProtoMan's race]] without a hit. **Damage dealt** is what enemies lose. Rocks and other obstacles keep their HP.

**HP after battle** on Full gives MegaMan his full HP back after every battle, one he ran from too, and on a [[Liberation_Missions|Liberation Mission]] his teammates after theirs.

**After a defeat** on Last save takes the run up again after GAME OVER, from where it was last saved and with full HP. A run saves itself on each layer's arrival and as a guardian's Guardian Data appears ([[Saves#When_a_run_is_saved]]). What a [[Guardians|guardian]] remembers of the battle stays ([[Deletion]]).

![GAME OVER, then back on the layer](clips/last-save-0310.gif)

**Healing prices** on Flat keeps the SubChips that heal at the first act's prices, at the [[Shops|Net Dealers]] and at [[Home_shop|AsterLand]]. Each counter still has one of them.

| SubChip | Flat | Rising to, in act 6 |
| --- | --- | --- |
| Heal25% | 100 | 700 |
| Heal50% | 500 | 1,400 |
| Heal100% | 1,000 | 2,800 |

**Random battles** on Half leaves out every other one BN6 rolls, on None all of them, and every exit is then open from the start. Guardians, duels, Servers and every battle MegaMan walks into or agrees to still start.

**Battle speed** slows the fight and nothing else: at 60% it runs at 36 frames a second instead of 60. The Custom screen, the results and the map keep BN6's pace, and so does the music.

![The same battle at 100% and at 60%](clips/battle-speed-0310.gif)

## The picture

### Colour filter

![Four of the NaviCust's colours without a filter](shots/navicust-nofilter-0310.png)
![The same blocks with Deutan](shots/navicust-deutan-0310.png)

BN6 tells some things by colour alone: which blocks of the NaviCust may touch, and whether a [[Mystery_Data]] is locked. The filter moves colours apart that an eye may take for one another.

| Filter | For eyes weak in |
| --- | --- |
| **Protan** | Red |
| **Deutan** | Green |
| **Tritan** | Blue |

While the cursor is on the line, the box below shows the NaviCust's six blocks and three kinds of Mystery Data as the screen has them now, so a player who has never been tested can turn it until all of them differ. Black, white and every grey stay as they are. **Filter strength** says how much of the filter is used. It reaches everything the game draws, on a [[Second_screen|second screen]] too, on top of [[Display#The_GBA's_screen|Colour correction]].

### Flashes

BN6 whitens the whole screen on strong chips and deletions. The Program Advance TwinLdrs does it twelve times in a row. On **Soft** a sudden bright picture comes in dim and grows light over the next second, so a single flash is a faint pulse and a row of them stays dark. A battle's opening white takes a little longer. Small things can still flicker, and neither the game nor this page calls it safe for anyone whom flashing pictures can harm.

### Shaking

On **Off** the screen holds still at quakes and heavy hits. A [[NetBattles|NetBattle]] and a crew's battle still shake, as the shake is part of what both players' games compare.

## Online

In the [[Net_Square]], in NetBattles and on the week's [[DeepNet]] everyone plays by the same rules, so the first seven lines rest there: the page shows them in grey, they keep their values, and they count again in the player's own run. The picture's lines work everywhere.

## What a run counts for

A run played with any of the lines counts for everything: [[Unlocks]], records and Emblems. Its summary's HELP says **Assist** and not which line it was, and so do the [[Anonymous_statistics]], where a player sends them.

## History

- {{v|0.31.0}}: the Accessibility page.
