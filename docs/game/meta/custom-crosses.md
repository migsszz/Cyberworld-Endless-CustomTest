---
type: Design
title: "Custom Crosses and characters"
description: "The player's own Hub OS characters, each set on Options' Mods page to be a Cross, a character who dives in MegaMan's place, an enemy met in a run, a buddy, or all of them, and OpenNetBattle's encounters as enemies and buddies; the games' own Navis who dive beside them: the Crosses, up to five at once, added past the ten and taking none of theirs, brought from the setup or given by a Navi with no Cross of his own; what a character becomes, and what of it is not carried over."
tags: [game, meta, crosses, characters, mods]
generated: { by: claude-code/claude, at: 2026-12-31T21:00:00Z }
sources:
  - id: owner
    resource: "conversation"
    title: "The owner's calls of 31 December 2026: a Cross, not a Soul; the same on every BN6 and hack; in Add-ons with a folder of the player's choice; replacing none; earned in a run or set at its start; several at once"
  - id: owner-charges
    resource: "conversation"
    title: "The owner's call of 31 December 2026: the custom Crosses use their mods' own charged attacks"
  - id: owner-characters
    resource: "conversation"
    title: "The owner's call of 1 January 2027: each mod a Cross or a character who replaces MegaMan, chosen when a run is set up, on a Mods page of their own"
  - id: owner-met
    resource: "conversation"
    title: "The owner's calls of 2 January 2027: the characters among the guardians, the tournament's entrants and the liberation's allies and foes, in the plain, EX and SP versions, no chip shown over them or named, their panels lit first; three switches a mod, Cross, Character and Enemy; the Navis a liberation plays on NAVI SELECT too"
  - id: owner-programs
    resource: "conversation"
    title: "The owner's calls of 1 January 2027: Crosses, Souls and Beast Out, or NaviCust programs instead, a choice of every run whoever dives; a character in a Cross wears his own body recoloured; his name and looks in dialogue and menus"
  - id: owner-encounters
    resource: "conversation"
    title: "The owner's calls of 2 January 2027: OpenNetBattle's encounters as enemies or buddies, on a tab of their own; a Buddy switch for characters too; CROSSSELECT's picture from the emotion window; the mods' specials and chip charges"
  - id: hub-os
    resource: "https://github.com/Hub-OS/Hub-OS"
    title: "The player packages: package.toml, entry.lua, .animation files and their pictures"
---

# Custom Crosses and characters

A player character made for Hub OS (a .zip, or its folder) becomes a Cross
of MegaMan's, or [dives in his place](#in-megamans-place). Nothing of one ships with the game: its files are the
player's, read as the core starts, on Gregar's cartridge and
[its hacks](../../rom/rom-hacks.md) alike.

## Where they come from

Options' **Mods** page, on the title's Game page under Add-ons, has a
**Mod folder** line (A chooses it, a phone copies what it finds in among
the ROMs), and under it each character found, with a page of four switches
behind A: **Cross**, **Character** (on NAVI SELECT), **Enemy** ([met in a
run](#met-in-a-run)) and **Buddy** ([beside MegaMan](../buddies.md)), any of them together. Characters in a `Crosses` folder among the
ROMs, or dropped on the ROMs screen, are found without choosing. A folder
just chosen makes its characters Crosses, those past the fifth Characters,
none an Enemy or a Buddy. A `crosses.txt` from before the switches has its Characters
as Enemies and Buddies too, as they were met then. Up to **five** are Crosses at
once, the rows CROSSSELECT has, counted over the page; past that the switch
stays off. A change of the Crosses plays from the next
start, the others at once.

The page has two tabs, turned with L and R: **CHARACTERS** and **ENCOUNTERS**, the
[foes of their own making](#encounters), who have the last two switches alone.

One made for **OpenNetBattle**, the engine the Hub OS grew from, is taken
the same: a .zip or folder with an `entry.lua` that has a `package_init` and
a `player_init`, and no `package.toml`. His name, HP, element and files are
read off those lines (`src/core/crossmod_onb.c`), his animations' older
names turned to the Hub OS's, his emotion windows taken in that engine's
order. His arm in a swing is a picture of its own there, put at his hilt.

The folder, the five, the characters, the enemies, the buddies and who dived last are lines in `crosses.txt` beside `settings.ini`.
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

## In MegaMan's place

With any mod set to Character a new run opens on **NAVI SELECT**
(`src/scenes/title_navi.c`), before the setup: two tabs, **BASE** with
MegaMan and [the games' own Navis](#the-games-own-navis) and **MODS** with
up to 64 of them, by portrait, nine in sight. With none the run opens on the
setup, whose Navi row leads to it, and there is no second tab; whoever dived last opens it too.
SELECT or a tap turns to the other tab, its cursor where it was, and Left
and Right go on from one into the other; L and R are his pages'. Beside them the one under the cursor, his name,
his charged attack and his battle body standing and firing. It starts on who dived last, so A goes on with him. B from the
setup comes back to it, and so does A on the **Navi** row the RUN page
opens with, where Left and Right still turn through them. A mod with no
portrait shows its battle body's head. The one chosen
is the run's, kept by his file's name (`run.character`), so CONTINUE has
him whatever the Mods page says since; with his file gone MegaMan dives on.

**His moves.** L on NAVI SELECT, or a tap on his body, turns to
MOVESET (`src/scenes/title_moves.c`): a row a move with its button, how it is
used, its damage at the Attack a run begins with (1) and what each Attack more
adds. The d-pad goes on through the Navis there, so two are compared without
leaving it, and L or B goes back. It lists what sets one apart: the buster,
the charged attack, what a held chip becomes and the special on B and back. The numbers are at no bonus,
against a foe with no weakness. Chips, and the Crosses the run's Form gives,
are the same for all and not on it.

**His programs.** R turns to PROGRAMS (`src/scenes/title_built.c`): what his
mod has built in, a row each with what it is, for [Full](#full-his-mods-programs)
below; one with none says so. The PET's STATUS screen has both pages in a run,
L and R again (`src/director/pet_navi.c`), on whoever dives, and PROGRAMS
there says whether the run has them on.

| His own | MegaMan's |
| --- | --- |
| his battle pictures, paler and brighter where BN6 has MegaMan so | HP, chips, NaviCust, buster |
| his walk, run and stand on the net, eight ways | his Souls and Beast Out, in MegaMan's looks |
| his portrait in a chat box, blinking and talking by his pictures | his voice and his lines |
| his emotion window for each mood he has one of, else his plain one | what each Cross does |
| his body in a Cross, in that Cross's colour | |
| his name in every line and menu, his body on the PET's status page | |
| his charged attack, as his Cross has it (below) | no element, no weakness, no chip or Buster bonus |

The charged attack is the one difference in play: a Cross's rules (its
bonus, its weakness to Breaker) belong to the Cross. Zero's saber is
stronger than MegaMan's shot and reaches two panels; what a character is
worth is left to who picks him.

**In a Cross** he keeps his body: the colour most of him is in is turned to
the Cross's (`src/core/crossmod_tint.c`), his hair, skin and greys left.
The mods have one body each, and MegaMan's in his place read as another
Navi jumping in.

**Forms or programs.** The setup's Form row has one more after the forms,
**Programs**, for MegaMan and the characters alike: a run with no Cross,
Soul or Beast Out. Whoever would give one gives NaviCust programs instead:
a guardian a second draft of three beside his own, none of them twice, and
ProtoMan's netbattle a program. The form is given up for room on the
board, a cost either way, not a stronger run. Each keeps his own last
choice; a character starts on Programs, MegaMan on his forms. It is a bit
of `Run.helpers` (`RUN_PROGRAMS`), so a run begun before it has forms.

**His name** stands for MegaMan's in our own lines, on the PET and its
second screen (`src/core/diver_name.c`) and in BN6's own, there cut to
MegaMan's seven letters at most, as the lines were set for them.

The week's net and every online dive have MegaMan. A seed makes the same
net whoever dives.

## Full: his mod's programs

A character whose mod has something built in gets one more choice on the
Form row, **Full** (the player's call of 1 January 2027): Programs, and
with it what the mod itself gives him, its limits and handicaps whole.
The row's note lists them before the run is begun, or says where they are
listed when they are too many for it. It is a second bit of
`Run.helpers` (`RUN_FULL`), and the run finds them again in his file, so
with the file gone MegaMan dives on without them.

| His mod has | In a run on Full |
| --- | --- |
| a `health` in its package (1000 is the Hub OS's own) | that share of MegaMan's 100 HP as the run begins; HPMemory adds to it as ever |
| `mega_boost`, `giga_boost` | the folder's MegaChips and GigaChips, past BN6's 5 and 1 |
| `dark_boost` | as many DarkChips from the start, by the seed; -3, the Hub's whole limit, takes them out of the run |
| SuperArmor, FloatShoes, AirShoes, UnderShirt, 1stBarrier, Shield given as he is made | the same of BN6's, with no room on the board taken |
| a Custom screen larger or smaller | the same, one to eight chips |
| a rule that doubles each hit | each hit takes twice its HP |
| a rule that doubles an element's, or an element of his own | that element's hits twice: an aqua body's weakness is Elec. Where the script sets none, the `element` of its package |
| no harm from poison panels | poison panels take nothing |
| bugs by chance each battle (AquaBug) | two of 1stBarr, NumbrOpn and a full buster, and one of the HP, Custom HP and buster bugs, new for each battle by the layer's seed; STATUS shows the buster |
| DarkChips that heal | 10% of his HP after a battle with one, and no max HP taken |

Only what the script does as he is made counts (`src/core/crossmod_traits.c`
reads its words, `player_init`'s own lines, and runs none of it): what a
form or an attack sets up in a function of its own is not built in. A mod's
forms, and a bug BN6 has no like of (a walk that goes its own way, four
seconds untouchable), are left out. A handicap comes with each gift, so Full
is another way to play him, and it opens nothing. A Liberation ally in play
has them for his battle, MegaMan's stats as they were after it, but neither a
share of HP nor a rule that doubles a hit: his HP is the board's. In the engine:
[the ROM's side](../../rom/custom-crosses.md#full).

## The games' own Navis

The seventeen a [Liberation](../liberation/mode.md) plays dive in any run: HeatMan, ElecMan, SlashMan,
EraseMan and ChargeMan, and with BN5's ROM its twelve. All are open from the
first run, as variety that gives no more than MegaMan has: his HP, chips and
NaviCust, and Programs for his forms, as a Navi is always himself. His walk,
portrait, name, emotion window and STATUS body are his. One in play is no ally
on a board and no guest. `src/director/run_hero.c` has who may dive.

- **BN6's five and ProtoMan fight as BN6 has them played**
  (`src/emu/navi_played.c`, [how](../../rom/custom-crosses.md#a-navi-of-the-games)), on a
  liberation's board too: HeatMan's flame, ElecMan's thunder, SlashMan's
  claws, EraseMan's scythe, ChargeMan's train, ProtoMan's wide slash and
  Reflect. Before, all wore their Cross or Soul, an ally's way of 2026: BN6's
  own code was there and unused.
- **BN5's other eleven fight as BN5 DS has them played**
  ([each one's](../../rom/bn5-navis-played.md)), no hack touching them: his charged attack, his shoes and
  armor, the chips he charges. Before, they had their Soul's.
- **On a hack** who stands in a Navi's place dives by its name, in the Cross
  the hack gives him. With its Enemies off and its Sprites on that stays so:
  its pictures of him have none for the cartridge's attacks.

## Met in a run

A mod whose Enemy is on is a foe, one whose Character is on a liberation's ally, and one whose Buddy is on a
[buddy](../buddies.md). The seed
draws them (`src/layer/own_foe.c`), never the one who dives, and the week's net
and a shared dive have none.

| Where | How often | In whose place |
| --- | --- | --- |
| an act's [guardian](../bosses/guardians.md) (`boss_own.c`) | one plain guardian in four | his HP, his Guardian Data and his record stay the guardian's |
| a [tournament](../tournament.md) | its second round, each time | the entrant's |
| a [liberation](../liberation/overview.md) | one board in four | the miniboss nearest the start, or the Darkloid where there is none |
| a liberation's allies, in any run | with the other guests | nobody's: his body, moves and programs |

**He fights** as BN6's other player of a NetBattle does, on side 1
(`src/online/rival_field.c`), and `src/online/rival_brain.c` holds his keys: a
saber's owner rushes the front, a gun's keeps his distance and changes rows, one whose
attack takes an area stays at the back. He uses his buster, his charged attack, his shield and
combo where he has them, and a hand of plain chips.

**His version** is that of the Navi he replaces: V1 plain, V2 and V3 **EX**, SP **SP**.

| | plain | EX | SP |
| --- | --- | --- | --- |
| Attack | 1 | 3 | 5 |
| waits between moves | his own | a fifth shorter | two fifths shorter |
| panels lit before a swing | 30 frames | 24 | 18 |
| kinds of chip | 2 | 4 | 6 |
| buster shots a round | his own | one more | two more |

**All he has from his plain version on** (the player's call of 2 January 2027): his buster, his charged
attack, his mod's shield, its combo, [its special and what a held chip does in it](#specials-and-held-chips). **A version up, two kinds of chip more**, as the
games' own bosses gain attacks:

| By his element, or how he fights | plain | EX also has | SP also has |
| --- | --- | --- | --- |
| Fire | FireBrn1, MiniBomb | FireHit1, Spreadr1 | FireSwrd, WaveArm1 |
| Aqua | WideSht, AquaNdl1 | BblStar1, TrnArrw1 | AquaSwrd, WaveArm1 |
| Elec | Thunder, DolThdr1 | ElcPuls1, AirShot | ElecSwrd, WaveArm1 |
| Wood | CornSht1, Boomer | RlngLog1, RskyHny1 | BambSwrd, WaveArm1 |
| Wind | AirShot, WindRack | Tornado, Spreadr1 | StepSwrd, WaveArm1 |
| Break | DrilArm, Cannon | AirHocky, AuraHed1 | IronShl1, TankCan1 |
| a saber, no element | LongSwrd, StepSwrd | WindRack, CrakShot | MoonBld, WideSwrd |
| a gun, no element (one of three, by who he is) | Cannon, Vulcan1 | Spreadr1, EnergBom | TankCan1, WaveArm1 |
| | Spreadr1, CrakShot | YoYo, MiniBomb | AuraHed1, WideSwrd |
| | AirShot, MiniBomb | Vulcan2, DublShot | WaveArm1, StepSwrd |

SP adds AreaGrab, while MegaMan has all his columns, and one Barr100 at half his HP. He goes
through his kinds in turn, the newest first. His
combo does a third of a player's, as it would take a third of MegaMan's HP at once otherwise, and no charged
blow of his is past 60 and 20 an Attack.

**Shown, not told.** BN6 has no switch for a boss's panels: each attack's own routine lights the
ones it will reach as it winds up, and an attack that runs along a row lights none. His do the same, by
BN6's patterns; a hit as he takes aim has him begin again. The chip he holds is not drawn over him nor its name
shown, AreaGrab's among them, and he has no sparks nor their sound as he charges, as BN6's bosses have none of it.
The same goes for one who fights beside MegaMan as a [buddy](../buddies.md).

## Encounters

OpenNetBattle has a second kind of mod, a mob: a foe with a script of his own and no player's moves. One that has
his character with him (`entry.lua` with a `package_build` and a `define_character`) is on the Mods page's
ENCOUNTERS tab. He is met where a character of the player's is, or comes along as a buddy, never worn or played:
he has no buster, no walk and no portrait. On the field and in a chat box BN6's Normal Navi stands for him.

His ranks are the versions: V1 plain, V2 and V3 EX, SP SP, each in its own colours, with the mod's HP or that of the Navi he
replaces, whichever is more, and the mod's damage (StarMan's 20, 40, 80 and 100). What he does is made anew like a
[charged attack of a mod's own](#what-a-cross-becomes), found by its name in his script; StarMan's are there, and two more a
version as the characters have:

| Version | Moves |
| --- | --- |
| plain | Star Arrow down a row, Falling Star on MegaMan's panel, Moon Dance round him and out |
| EX | and Twin Arrow (two rows), Star Shower (three in turn) |
| SP | and Star Line (a column at once), Twin Moon |

He warps between them. The panels are lit first, as the mod has them. The mod's background and music are left out, and
so is one whose file only asks for a character that is in another.

## What a Cross becomes

| Its battle pictures | The Cross |
| --- | --- |
| have a state named for a saber, sword or slash | charged shot a sword's slash in its own pictures, Sword chips +50 |
| have none | the charged shot its script names (below), Buster +1 |

Either is weak to Breaker, as a Cross without an element would be weak to
nothing. Two kinds and one weakness keep it level with the ten, whatever
its author gave it: a variety, not a power. Its battle pictures and its
emotion window are its own, and the picture on CROSSSELECT's row is the face in that window, as the ten's are (its
portrait where the window is empty, which then has the portrait's eyes in battle too). Beast
Out is Gregar's, or a hack's own final form.

**Its own charged attack** is BN6's own of the same one, found by the words
of its script, which is read and never run. BN6 has each of them, in
Gregar as in its hacks, so none needs another ROM but Bubbler, BN4's:

| Its script | In the Cross |
| --- | --- |
| a saber or sword (60 and 20 an Attack, two panels deep) | SlashCross's slash, the same numbers and panels, in its own pictures. Zero's is the end of [his combo](#zeros-own-moves) |
| the Triple Buster card (Bass, gold, the form he starts in), or a file of its own called that (BassSV) | Shooting Buster, 5 an Attack a shot |
| the Hell's Rolling card | Hell's Rolling, 10 an Attack |
| its own Hell's Rolling for a held chip (Battle Network 4.5's Bass) | A held 60 frames on a Null chip that stops no time: Hell's Rolling, 17 and 3 an Attack each blow. BN6's wheel strikes some three times in passing and the mod's once, at 50 and 10 |
| a poison wave (Medicine) | BN6's ground wave in violet, 8 an Attack; whom it strikes is poisoned, a point each 7 frames for 42 frames a Rapid, and grass it crosses on the other side turns to poison |
| its own cannon and sword for a held chip (DiVE) | A held 50 frames: a Null chip a cannon's burst, 80 and 10 an Attack; a Sword chip a LifeSword swung twice, 50 and 15 each |
| the Bubbler card (AquaBug) | BN4's Bubbler, 20 and 10 an Attack, bursting one panel behind; held 65 frames, 5 fewer a Charge |
| one of its own, of the thirteen below | that attack, made anew in BN6 |
| MegaMan's `Buster.new` | MegaMan's charged shot, at its own damage an Attack (Hub Style's 16; 20 at most) |
| anything else | MegaMan's charged shot |

**Attacks of a mod's own** (`src/core/crossmod_strike.c`) are told by the name their script has for them and the
pictures that go with it, and made anew from BN6's own hits and waves in the mod's pictures. The numbers are the script's:

| Attack | Whose | What it does | Damage | Held |
| --- | --- | --- | --- | --- |
| Tornado | AirMan | runs down the row, pushes a panel back and strikes again there, three times at most | 5 + 5 an Attack, Wind | 90 |
| Spark Arm | FlashMan | the three rows of the column ahead | 20 + 20, Elec | 70 |
| Seek Planet | PlanetMan | flies and turns into a foe's row | 20 + 20, Wood | 85 |
| Junk Press | JunkMan | his arms, three panels ahead | 40 + 20, Breaking | 95 |
| Metal Fist | MetalMan | steps up to the first foe of his row, breaks the panel | 90 + 20, Breaking | 120 |
| Fire Arm | FireMan | flames down the whole row | 15 + 25, Fire | 90 |
| Strike Burner | BurnerMan | a flame three panels long, three blows | 30 + 20 each, Fire | 95 |
| Hadouken | TorchMan | a fireball down the row | 20 + 20, Fire | 75 |
| Magician Girl | Yami Yugi | she appears before him and sends a spell down the row | 30 + 15 | 70 |
| Casket Bike | Red Django | rides down the row and back, over holes | 100 + 10, Breaking | 120 |
| Wood Shuriken | Kunoichi | a quick star down the row | 2 an Attack, Wood | 20 |
| Thorn | PlantMan | a thorn down the whole row | 5 + 10, Wood | 100 |
| Ice spikes | Berkana | out of the second and third columns ahead, row by row | 30 + 20, Aqua | 100 |

Held is the frames B is down, five or ten fewer a Charge. Three are less than in the mod: Hadouken's other motions, the
rest of Yugi's cards and Django's sun gauge are not there.

### Specials and held chips

Two more things a script can have, as a Cross, in MegaMan's place, as a foe and as a buddy alike
(`src/core/crossmod_chips.c`, found by their words as the attacks are; the player's call of 2 January 2027). The
damage and the frames are the scripts' own.

**B and back:**

| Special | Whose | What it does | Again after |
| --- | --- | --- | --- |
| Anti-damage | Kunoichi | BN6's AntiDmg: struck in the next half second he was a decoy, and his stars come down for 10 an Attack | 70 frames |
| Reflect | Serenade | BN6's Reflect, a wave of 30 and 10 an Attack down the row | 40 |
| Wind blast | AirMan | three rows of wind, 5 an Attack, each pushes a panel back | 600 |
| Fire grenades | FireMan | three at the foe's column, 10 an Attack each | 480 |
| Burst | TorchMan | flames all round him, 5 an Attack | 180 |
| Vines | PlantMan | three in turn under the nearest foe, 5 and 5 an Attack, and he is held | 1000 |

**A held**, on a chip of one element that stops no time:

| Chip | Whose | What it becomes | Held |
| --- | --- | --- | --- |
| Sword | Kunoichi | itself, a step up to the nearest foe and back for it. Her mod steps behind the foe; BN6's own step is before it | 20 |
| Wind | AirMan | itself, and two tornados beside him, 5 and 5 an Attack | 45 |
| Fire | BurnerMan | itself, and a burner on the foe, 15 and 10 | 60 |
| Fire | FireMan | a fire tower that walks the row after a foe, 20 an Attack | 98 |
| Elec | FlashMan | BN6's FlashBomb, 20 and 20 | 60 |
| Wood | PlanetMan | itself, twice as strong | 90 |
| Breaking | MetalMan | itself, half as strong again | 90 |
| Aqua | Berkana | an ice cube that slides down the row, the chip's own damage | 100 |
| no element | Red Django | a big bomb on the third panel ahead and round it, 70 and 10 | 30 |
| no element | Serenade | her panel holy, for 10% of her HP as in her mod | 100 |

One whose own picture the mod has not is left as MegaMan's. Not there: Serenade's sleep (its card is not in her
mod), JunkMan's Poltergeist, BassSV's card and Dark MegaMan's Dark Unison.

### Where things are drawn

What BN6 draws on him goes where the mod has his hands and head, not where
MegaMan's are: a chip's icon over a tall one's head (beside it in the top
row, where the Custom gauge leaves no room), guns on his arm, blades in his
hand.

A chip that stops time never charges, by the mods' own rule
(`not card.time_freeze`): AreaGrab, which the hacks call AreaEatr, and every
Navi chip are used at once. NAVI SELECT names a character whose held chips
charge ("+ chips") and the Navi row's note says which.

What a script gives one of its forms is not his: Hub Style's held chips are
his DiVE form's, which he cannot change into here. One called only MegaMan
goes by its long name (DarkMegaMan).

The wave is Medicine's in what it does, not in its art: the mod's poison is
a status of Hub OS's, and BN6 has poison only underfoot, so BN6's own count
of it is set on whoever is struck. A wave that has passed still strikes one
who steps back into it, as BN6's do.

A cape his script puts on him for good, a second sheet kept in step with
his (Bass's), is drawn over his pictures.

Bass keeps the form
he starts in, so his silver one's attack is not there, nor BassSV's six
forms, nor DiVE's for a held Wind chip, which is another mod's.

## Zero's own moves

A mod that draws a gun, three saber slashes and a shield (the Hub OS's Zero
and both of OpenNetBattle's) fights with them, as a Cross and in MegaMan's
place alike. The player's calls of 1 January 2027 for the buttons; the
damage of the shield's throw and of the combo is the player's too (the mod has 5 an Attack, and 96 in all at Attack 1).

| Button | Move |
| --- | --- |
| B | his gun in place of the arm cannon, with its own flash: BN6's buster in all else |
| B held | his gun's charged shot, MegaMan's 10 an Attack, in his own sparks as it charges |
| B and back | his shield up, whichever of the two is pressed first (as soon as a step or a blow lets him, within 16 frames; not with a charge begun), 40 frames at least and 60 at most while a button of it is held; what would be blocked by BN6's Shield is. B again throws it down the row and back, over holes, 20 each way and 10 more an Attack past the first |
| A held 50 frames on a Sword chip | his three slashes, 30 each and 12 more an Attack past the first, then the charged one, 150 and 36 more: 240 at Attack 1, 528 at 5. The chip is spent, its own power not counted |

The combo ends where the player says: a way or B pressed anew breaks it off
at once, and he walks, shoots or raises his shield. That leaves the big last blow on
the table, and standing through all four (72 frames) is its price.
The first three reach what a WideSword and a LongSword do together (three rows
before him and the second panel of his own), the last what a LifeSword does (two columns, three rows). Each of the four
counters an enemy about to attack, as a sword chip does; the thrown shield does not. The first three flinch and do not flash, so a Navi in his row is held for
the next: his attack is broken off for 23 frames and no gap is longer. What BN6's
swords do not stop (a virus, SuperArmor) moves and attacks on. BN6's own slash is not drawn over his.

BN6's Shield and Reflect in the NaviCust become his shield, and so does the
one SF Black Ace and Red Joker give MegaMan from the start; AntiDmg goes
before it. In a Cross of his it is always there.

**Not carried over:** its Lua, so no attack BN6 has none like, HP, chip
limits, form changes or sounds. It needs pictures drawn to BN6's size; one
too large is refused, and its line says so.

**Where not:** online, where every machine plays the ROM's own; and in the
builds with no room past the cartridge (gpSP's, the PSP's among them).

How it is done: [Custom Crosses and characters in BN6's engine](../../rom/custom-crosses.md).
`tests/scenarios/custom_crosses.py` plays made-up Crosses and characters,
`custom_foes.py` the same as foes and allies, `base_navis.py` the games' own.
