---
type: Design
title: "Accessibility"
description: "Options' Accessibility page: lines that let a player set the damage, the HP after a battle, what a deletion ends, the healing prices, the random battles and a fight's pace in their own runs, and a colour filter, softer flashes and a still screen everywhere. What each line does and how, where they rest, what other games offer and what was left out."
tags: [game, ui, settings, accessibility, balance]
generated: { by: claude-code/claude-opus-5-6, at: 2026-12-29T17:06:04Z }
sources:
  - resource: src/core/assist.h
  - resource: src/core/options_assist_text.c
  - resource: src/director/assist_run.c
  - resource: src/director/battle_hurt.c
  - resource: src/core/fast_forward.c
  - resource: src/gfx/colour_filter.c
  - resource: src/core/options_colours.c
  - resource: src/gfx/flash_soft.c
  - resource: src/emu/shake_off.c
  - resource: tests/scenarios/assists.py
  - resource: tests/test_colour_filter.c
  - id: starforce
    resource: "https://www.rpgsite.net/review/19941-mega-man-star-force-legacy-collection-review"
    title: "RPG Site on Mega Man Star Force Legacy Collection's Assist Mode, read on 2026-12-29"
  - id: starforce-damage
    resource: "https://www.gamegrin.com/previews/mega-man-star-force-legacy-collection-preview/"
    title: "GameGrin on the same, read on 2026-12-29"
  - id: starforce-escape
    resource: "https://nintendoeverything.com/mega-man-star-force-legacy-collection-review-for-nintendo-switch/"
    title: "Nintendo Everything on the same, read on 2026-12-29"
  - id: deadcells
    resource: "https://www.nintendolife.com/news/2022/06/dead-cells-accessibility-focused-update-adds-assist-mode-difficult-options-and-more"
    title: "Nintendo Life on Dead Cells' Assist Mode, read on 2026-12-29"
  - id: rogue-legacy
    resource: "https://gamerant.com/rogue-legacy-2-difficulty-house-rules-achievements/"
    title: "Game Rant on Rogue Legacy 2's House Rules, read on 2026-12-29"
  - id: hades
    resource: "https://inverse.com/gaming/hades-god-mode-interview"
    title: "Inverse's interview on Hades' God Mode, read on 2026-12-29"
  - id: celeste
    resource: "https://www.vice.com/en/article/celeste-assist-mode-change-and-accessibility"
    title: "Vice on Celeste's Assist Mode, read on 2026-12-29"
  - id: gag-speed
    resource: "https://gameaccessibilityguidelines.com/include-an-option-to-adjust-the-game-speed/"
    title: "Game Accessibility Guidelines on game speed, read on 2026-12-29"
  - id: gag-difficulty
    resource: "https://gameaccessibilityguidelines.com/allow-difficulty-level-to-be-altered-during-gameplay-either-through-settings-or-adaptive-difficulty/"
    title: "Game Accessibility Guidelines on difficulty during play, read on 2026-12-29"
  - id: xag-108
    resource: "https://learn.microsoft.com/en-us/gaming/accessibility/xbox-accessibility-guidelines/108"
    title: "Xbox Accessibility Guideline 108, difficulty options, read on 2026-12-29"
  - id: xag-117
    resource: "https://learn.microsoft.com/en-us/gaming/accessibility/xbox-accessibility-guidelines/117"
    title: "Xbox Accessibility Guideline 117, visual distractions and motion, read on 2026-12-29"
  - id: xag-118
    resource: "https://learn.microsoft.com/en-us/gaming/accessibility/xbox-accessibility-guidelines/118"
    title: "Xbox Accessibility Guideline 118, photosensitivity, read on 2026-12-29"
  - id: xag-103
    resource: "https://learn.microsoft.com/en-us/gaming/accessibility/xbox-accessibility-guidelines/103"
    title: "Xbox Accessibility Guideline 103, additional channels for visual and audio cues, read on 2026-12-29"
  - id: gag-colour
    resource: "https://gameaccessibilityguidelines.com/ensure-no-essential-information-is-conveyed-by-a-fixed-colour-alone/"
    title: "Game Accessibility Guidelines on fixed colours, read on 2026-12-29"
  - id: igda-filters
    resource: "https://igda-gasig.org/how/platform-level-accessibility-recommendations/do-not-implement-colorblind-filters/"
    title: "IGDA Game Accessibility SIG, Do not implement colorblind filters, read on 2026-12-29"
  - id: overwatch
    resource: "https://mic.com/articles/169549/overwatch-colorblind-mode-ing-sucks-says-a-top-player-and-the-community-agrees"
    title: "Mic on Overwatch's colour-blind modes in 2017, read on 2026-12-29"
  - id: true-colors
    resource: "https://news.xbox.com/en-us/?p=159590"
    title: "Xbox Wire on Life is Strange: True Colors' accessibility, read on 2026-12-29"
  - id: daltonlens
    resource: "https://daltonlens.org/opensource-cvd-simulation/"
    title: "DaltonLens' review of open source simulations of colour vision deficiency, read on 2026-12-29"
  - id: android-daltonizer
    resource: "https://android.googlesource.com/platform/frameworks/native/+/33d1119/services/surfaceflinger/Effects/Daltonizer.cpp"
    title: "Android's Daltonizer, read on 2026-12-29"
---

# Accessibility

**Options › Access** holds the lines a player may turn to play their own
runs their own way. The owner asked for it on 29 December 2026: some
players "just want to enjoy the ride without the hard challenge", and one
had asked whether the rise in healing prices could be switched off.

Every line comes as the game was designed. A choice counts from the next
frame on, in the middle of a run too, and is kept in `settings.ini`.

| Line | Choices, the game's own first | What it changes |
| --- | --- | --- |
| Damage taken | 100%, 75%, 50%, 25%, None | the HP MegaMan loses in battle |
| Damage dealt | 100%, 150%, 200%, 300% | the HP enemies lose |
| HP after battle | As it is, Full | MegaMan's HP as he comes back to the map |
| After a defeat | Run ends, Last save | what a deletion leads to |
| Healing prices | Rising, Flat | [the SubChips that heal](economy/subchips.md), dearer act by act or not |
| Random battles | All, Half, None | how many of BN6's random battles come |
| Battle speed | 100%, 90%, 80%, 70%, 60% | the pace of a fight |
| Colour filter | Off, Protan, Deutan, Tritan | colours an eye takes for one another, moved apart |
| Filter strength | 100%, 75%, 50%, 25% | how far, once there is a filter |
| Flashes | Full, Soft | sudden bright pictures |
| Shaking | Full, Off | the screen in quakes and heavy hits |

## Where they count

The first seven change how the game plays. They count in the player's own
runs alone. [The week's net](../online/weekly-net.md) and
[the Net Square](../online/square/) are the same for everyone, so there the
seven rest as if set to their first choice. Each keeps its value, shown in
grey, and its note says so. The page's label over the note reads SINGLE
PLAYER on those lines. The rest change only the picture and count
everywhere, but for the two limits of Flashes and Shaking below.

A run played with any of the seven counts for everything: unlocks,
records, Emblems. That is the owner's call for the
[helpers](meta/decisions.md) of 28 September 2026, "an accessibility dial;
the summary names them", and it holds here. The summary's HELP and the
statistics say **Assist** and nothing more. Which line it was is the
player's own business.

The helpers stay where they are, in a new run's setup. They are part of a
run and chosen with its folder. These lines belong to the player: they
hold for every run, and can be turned in the middle of a hard one.

## What each line does

**Damage taken and dealt.** Every HP a battle takes passes one
instruction of BN6's ([Battle](../rom/battle.md)), and one hook there
scales it (`src/director/battle_hurt.c`). What a hit leaves of a point is
carried to the next, so a drain of 1 HP at a time is halved too. Poison
and a NaviCust bug's drain count as damage taken. Rocks and other
obstacles keep their HP. On None MegaMan still flinches, and a hit still
counts in [ProtoMan's race](rival.md), where being untouched is the bet.

**HP after battle.** Full after every battle, one MegaMan ran from as
well, and a teammate's after his in a
[Liberation Mission](liberation/).

**After a defeat.** BN6's GAME OVER plays, then the run goes on from its
last save with full HP. The run saves itself on each layer's arrival and
as a guardian's Guardian Data appears, so the way back is short. What the
profile keeps, a guardian's or Chaud's record of that loss, stands.

**Healing prices.** Flat holds them at the first act's 100, 500 and 1,000
zenny. Rising is [as designed](economy/subchips.md#what-a-full-heal-costs-late),
up to 700, 1,400 and 2,800. One heal a counter stays the rule on both.
Turned with a shop's list open, the prices there follow at once.

**Random battles.** BN6 still rolls for one as MegaMan runs. Half leaves
out every other battle that comes up, None all of them, and BN6 counts
his steps afresh as after a battle. On None a layer owes no battle either,
so its exit is open from the start, and turning the line opens one that
was shut ([The battle floor](progression/structure.md#the-battle-floor-26-october-2026)).
On Half it owes its one as ever. Guardians, duels, servers and every other
battle he is asked to or walks into still start.

**Battle speed.** A fight below 100% lets some of the loop's updates pass
without a frame of BN6's: at 60%, 36 frames a second for 60. Only the
fight slows. The Custom screen, the results and the map keep BN6's pace,
and a Virus Battler's fight does too, since nobody plays it. The music
keeps its pace and pitch. Each frame's sound effects are heard longer at
their own pitch ([The core's sound](../engine/emulation/core-sound.md)).
A button pressed in an update without a frame is kept for the next one.

**Shaking.** BN6 has one routine that shakes its camera, on maps and in
battle. With Off, two hooks make its step zero
([ROM data](../rom/game-state.md)). The random numbers it draws are drawn
as ever, so nothing else in the battle changes. The engine's own quakes
ask the same setting.

## Flashes

BN6 whitens the whole picture when a strong chip or a deletion calls for
it. TwinLdrs, a Program Advance, does it twelve times in about a hundred
frames, each time by 0.72 of a white picture's light. Xbox's guideline
counts a change of a tenth as a flash and wants no more than three a
second ([Xbox 118][xag-118]).

Soft measures the light of each picture the core makes
(`src/gfx/flash_soft.c`): the mean over every seventh pixel of its
channels' squares, weighted as the eye weighs them. A rise of up to 0.03
of white's light shows at once. Beyond that the picture goes under black
and comes up by 0.006 a frame. A fall shows at once. So a single flash is a
faint pulse, and a row of them stays dark.

Measured in the fights of 411 chips, one after another: on Full, TwinLdrs'
twelve and FlmHook's two of 0.69 within 7 frames stand out, and every other
rise is at most 0.18. On Soft none of the two chips' flashes rises by a
tenth. What is left are single rises of 0.14 (WideBrn) and 0.11 (PwrWave),
Program Advances as well.

It costs something. A bright place after a dark one takes up to a second
to come up, and a battle's opening white takes about 50 frames for 17.
Small things that flicker still do, since the whole picture is measured.
The page says so, and neither it nor the guide calls this safe for anyone.

It reaches a [NetBattle](../online/arena/) and a crew's battle too, whose
picture passes the same measure. Shaking does not: an online battle
compares its players' memory, and the shake is part of it.

## The colour filter

The owner asked for it on 29 December 2026. BN6 tells some things by
colour alone. A NaviCust program's colour decides what it may touch
([The NaviCust](navicust.md), 5). A Mystery Data's says whether it is
[locked](../world/level-design/purple-data.md) or
[a gamble](../world/level-design/red-data.md). An eye weak in red or in
green hardly tells a yellow block from a green one. One weak in blue hardly
tells green data from blue, or a yellow block from a white one.

Each filter moves the difference such an eye misses into a colour it does
see (`src/gfx/colour_filter.c`):

| Filter | For an eye weak in | What it adds, in light |
| --- | --- | --- |
| Protan | red | 0.5 of (green less red) to blue |
| Deutan | green | 0.35 of (green less red) to blue, 0.1 of it to green |
| Tritan | blue | 0.4 of (green less blue) to red, 0.15 of (blue less red) to green, 0.3 of (green less red) to blue |

In a grey those differences are none, so black, white and every grey stay
as they are, and the PET's white pages with them. Filter strength scales
the three. Its line is there while a filter is on.

**How the shares were found.** Each eye was simulated at its full loss:
Viénot 1999 for red and green, Brettel 1997 for blue, as DaltonLens'
review of the methods advises ([DaltonLens][daltonlens]). How far apart it
has two colours was measured in CIEDE2000, where a difference of 1 or 2 is
about the least an eye notices. The two closest of each kind, without the
filter and with it:

| Eye | NaviCust blocks | Mystery Data |
| --- | --- | --- |
| Protan | 4 to 18 | 34 to 29 |
| Deutan | 10 to 17 | 20 to 23 |
| Tritan | 11 to 16 | 8 to 18 |
| Full colour vision, no filter | 22 | 34 |

A milder loss gains too: at 60% of it and half the filter, the closest
blocks go from 10 to 16 for red and from 13 to 17 for green, and the
closest data from 20 to 23 for blue. Two known filters were tried first, at
full strength. Fidaner's, which hands 0.7 of what red loses to green and
blue, leaves the eye weak in blue at 9 and 7.
[Android's][android-daltonizer] leaves the one weak in red at 9 and the one
weak in blue at 2. So these shares were fitted to BN6's own colours.

**What it costs.** A filter changes every colour, so it also brings some
closer. In 659 frames of the game, the neighbouring pixels a full-colour
eye tells apart at once and the simulated one hardly went from 0.51% to
0.83% for red, from 0.27% to 0.23% for green and from 0.85% to 0.88% for
blue. Most of it is shading inside a tile.

Accessibility groups warn about that. The IGDA's says that one filter for
a whole picture spoils other colours and makes new clashes, and prefers
shapes, or changing only the colours that matter ([IGDA][igda-filters]).
Game Accessibility Guidelines call filters "a blunt instrument", fit where
the colours themselves cannot change
([Game Accessibility Guidelines][gag-colour]), and Overwatch's players
complained of one that "changes every single color on your screen"
([Mic][overwatch]). Here the colours are the cartridge's. So the filter was
fitted to the few that carry a rule, greys are left alone, it has a
strength as Life is Strange: True Colors gives its own
([Xbox Wire][true-colors]), and it comes switched off. The engine's own
screens still pair a colour with a word or a shape, as they did
([Xbox 103][xag-103], [Colour by role](../design/palette.md)).

**Choosing one.** The filters' names say little to a player who has never
been tested. Fortnite puts test plates beside its own
([Settings screens elsewhere](../engine/settings-screens.md)). Here the box
shows the things themselves beside the note (`src/core/options_colours.c`):
the NaviCust's six blocks and the Mystery Data's blue, green and purple, as
the screen has them now. Off asks "Can you tell all of these apart?", and
turning the line answers.

**Where it reaches.** Everything the game draws, on both screens, as the
last step of the colours' table ([The GBA's screen](../engine/lcd.md)).
The touch controls and the pictures of the cartridges on the ROMs screen
keep their colours.

Nobody who needs it has tried it yet. The numbers say which colours come
apart for a simulated eye, not how the game looks to a person.

## What others offer

Capcom's own Star Force collection has the closest list: an encounter rate
"from zero encounters all the way up to 'high'", the buster's damage "up to
500%", zenny up to 500% and healing after each battle
([RPG Site][starforce]), damage taken down "up to 100%"
([GameGrin][starforce-damage]) and a guaranteed escape
([Nintendo Everything][starforce-escape]). Players of this series know
those lines, so the first, second, third and sixth here follow them.

Roguelikes add what a lost run costs. Dead Cells lets a player
"resurrect from the beginning of the biome" and scales damage in steps
([Nintendo Life][deadcells]). Rogue Legacy 2's House Rules leave
achievements alone ([Game Rant][rogue-legacy]). Hades' God Mode takes 20%
off damage and 2% more with each death, up to 80%
([Inverse][hades]). A fixed choice was taken over a rising one: the player
sees what it is and decides.

Three rules came from the guidelines:

- **Any time.** Difficulty can change during play, not at the start alone
  ([Game Accessibility Guidelines][gag-difficulty], [Xbox 108][xag-108]).
- **No verdict.** Celeste's first text on its Assist Mode told players how
  the game was meant to be played, and its makers rewrote it because it
  set people apart ([Vice][celeste]). The notes here say what a line does,
  never who it is for or what is recommended. The page has no "easy".
- **Speed and stillness are settings.** Slowing a game helps people who
  read or react more slowly ([Game Accessibility Guidelines][gag-speed]),
  and shaking should be one a player can switch off
  ([Xbox 117][xag-117]).

The owner's other game, Dungeons of Infinity and Beyond, gave the page its
shape: one Accessibility page for motion, light and play, assists kept
apart from the save, a victory that only says it was helped. Its infinite
hearts became Damage taken's None. Its flickering fire, light in dark rooms
and room transitions have no counterpart in BN6.

## Left out

- **A guaranteed escape.** Random battles on None or Half does the same
  earlier, and the other battles are ones a player walks into.
- **More zenny, cheaper shops.** The economy is what makes a shop a
  choice. Healing prices touch the one rise players asked about.
- **An automatic Charge Shot, or a held one.** The buster fires while B is
  held already. Doing the charging for the player comes close to playing
  for them, and nobody has asked.
- **Marks on the blocks and the data.** The guidelines prefer a shape to a
  filter. BN6 draws both itself, so a mark would lie over its art. The
  thing to try next if players find the filter is not enough.
- **A filter for an eye without any colour.** It has brightness alone to
  move a difference into, and that would repaint the game.

## The page

The tab reads ACCESS, since ACCESSIBILITY does not fit beside three
others. The band over the page has the whole word. It stands before Game,
so that one press of L from Display still reaches Game.

START puts the page's lines back after a Yes, as on Options' other
pages ([Setup and settings](../design/settings.md)).

## Checked

`tests/scenarios/assists.py` plays each line beside the game as designed,
and with every line turned in the Net Square and the week's net.
`tests/scenarios/screens_options.py` turns each line, restarts, puts them
back and works the pages with a finger. `tests/test_assist.c` holds the
words, the rest, that every note fits its box and the measure of a flash,
`tests/test_colour_filter.c` the pairs each eye mixes up, the greys and the
picture shown through a filter, and `tests/test_frame_pace.c` a slower
fight's sound without a gap. On 13 screens with Deutan every pixel is the
filter's of the same frame without it, but under something translucent
(by 21 of 255 at most). Not yet tried: a real handheld, a slower fight's
sound by ear, and the filter by a player who needs one.

[starforce]: https://www.rpgsite.net/review/19941-mega-man-star-force-legacy-collection-review
[starforce-damage]: https://www.gamegrin.com/previews/mega-man-star-force-legacy-collection-preview/
[starforce-escape]: https://nintendoeverything.com/mega-man-star-force-legacy-collection-review-for-nintendo-switch/
[deadcells]: https://www.nintendolife.com/news/2022/06/dead-cells-accessibility-focused-update-adds-assist-mode-difficult-options-and-more
[rogue-legacy]: https://gamerant.com/rogue-legacy-2-difficulty-house-rules-achievements/
[hades]: https://inverse.com/gaming/hades-god-mode-interview
[celeste]: https://www.vice.com/en/article/celeste-assist-mode-change-and-accessibility
[gag-speed]: https://gameaccessibilityguidelines.com/include-an-option-to-adjust-the-game-speed/
[gag-difficulty]: https://gameaccessibilityguidelines.com/allow-difficulty-level-to-be-altered-during-gameplay-either-through-settings-or-adaptive-difficulty/
[xag-108]: https://learn.microsoft.com/en-us/gaming/accessibility/xbox-accessibility-guidelines/108
[xag-117]: https://learn.microsoft.com/en-us/gaming/accessibility/xbox-accessibility-guidelines/117
[xag-118]: https://learn.microsoft.com/en-us/gaming/accessibility/xbox-accessibility-guidelines/118
[xag-103]: https://learn.microsoft.com/en-us/gaming/accessibility/xbox-accessibility-guidelines/103
[gag-colour]: https://gameaccessibilityguidelines.com/ensure-no-essential-information-is-conveyed-by-a-fixed-colour-alone/
[igda-filters]: https://igda-gasig.org/how/platform-level-accessibility-recommendations/do-not-implement-colorblind-filters/
[overwatch]: https://mic.com/articles/169549/overwatch-colorblind-mode-ing-sucks-says-a-top-player-and-the-community-agrees
[true-colors]: https://news.xbox.com/en-us/?p=159590
[daltonlens]: https://daltonlens.org/opensource-cvd-simulation/
[android-daltonizer]: https://android.googlesource.com/platform/frameworks/native/+/33d1119/services/surfaceflinger/Effects/Daltonizer.cpp
