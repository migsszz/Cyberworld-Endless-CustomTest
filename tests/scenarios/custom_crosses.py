"""The player's own Crosses (docs/game/meta/custom-crosses.md) from made-up
Hub OS characters, all five that can be on at once: they join the ten and
take none of theirs. A Navi with no Cross of his own (BN5's ToadMan) gives
one of them; FORMS lists them after the ROM's own, the spares scrolled
past five; CROSSSELECT offers the five chosen, the ROM's own beside them,
and MegaMan crosses into one, its own art put in one of the unlisted
Crosses' places. And two more who dive in MegaMan's place: each turned
into that on Options' Mods page, chosen as a run is set up, kept by the
run through CONTINUE and a return to the title, and MegaMan again with
his file gone."""

import os
import struct
import zlib

from extras_dark import ARRIVE, BURN, HELD, PICK, battle

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
FOLDER = os.path.join(ROOT, '.build', 'custom-crosses')
NAMES = ('Alpha', 'Bravo', 'Carol', 'Delta', 'Echo')
GIVEN = '50 HP, 2x damage, SuperArmor, No DarkChips, Custom+2, Mega+2, Giga-1'
DIVERS = ('Foxtrot', 'Golf')
ALONE = ('Hotel', 'India', 'Juliet', 'November')   # (November: a held sword chip with a step up, and a decoy on B and back)
# (one with moves of his own drawn: a gun, a saber's three slashes, a shield in a sheet past his own, sparks as he charges)
THROWER = ('Mike',)   # (one with a charged attack of his own, a tornado)
OWNED = ('Kilo', 'Lima')   # (Lima with a walk and a portrait besides, so whoever a run has him be)
OWN_STATES = ('BUSTER', 'CBUSTER', 'Z-SABER_1', 'Z-SABER_2', 'Z-SABER_3')
SHIELDS = ('SHIELD_START', 'SHIELD_LOOP', 'SHIELD_END', 'SHIELD_THROW', 'BOOMERANG')
# (what each says of its charges: crossmod_moves.c reads the words)
SCRIPTS = {
    'Alpha': b'player.charged_attack_func = function() return card("x.HelzRoln") end\n',
    'Carol': b'local bub = from_package("x.Bubbler")\nplayer.charged_attack_func = function() return card(player, bub) end\n',
    'Foxtrot': b'player.charged_attack_func = function() return card("x.HelzRoln") end\n',
    'Delta': b'player.charged_attack_func = function()\n return Buster.new(player, true, player:attack_level() * 16)\nend\n',
    'Mike': b'player.charged_attack_func = function() return create_tornado(player) end\n',
    'November': b'player.calculate_card_charge_time_func = function(_, c)\nif c.element == Element.Sword then\nreturn 20\nend\nend\n'
                b'player.charged_card_func = function(_, c)\nreturn step:wrap_action(a)\nend\nplayer.special_attack_func = function()\nreturn create_antidamage(player)\nend\n',
    'Hotel': b'local wave = require("blightwave/entry.lua")\nplayer.charged_attack_func = function() return wave(player) end\n',
    'India': b'local helz = require("attacks/helz_rolling.lua")\nplayer.charged_card_func = function(self, c)\n'
             b'if c.element == Element.None then return helz(player) end end\n',
    'Bravo': b'require("x/cannon.lua") require("x/sword.lua")\nplayer.charged_card_func = function(self, c)\n'
             b'if c.element == Element.None then return cannon() elseif c.element == Element.Sword then return sword() end end\n',
}
# (and what Golf has built in, in his package and as he is made: crossmod_traits.c)
LIMITS = {'Golf': b'health = 500\nmega_boost = 2\ngiga_boost = -1\ndark_boost = -3\n'}
MADE = {
    'Juliet': b'function player_init(player)\n  local eats = AuxProp.new()\n    :require_card_class(CardClass.Dark)\n'
              b'    :with_callback(function() player:set_health(player:health() + 100) end)\n  player:add_aux_prop(eats)\nend\n',
    'Golf': b'function player_init(player)\n  player:boost_augment("x.Programs.SuperArmor", 1)\n  player:boost_augment("x.Programs.Hand+", 2)\n'
            b'  local hurt = AuxProp.new()\n    :require_hit_damage("DAMAGE", Compare.GT, 0)\n    :increase_hit_damage("DAMAGE")\n  player:add_aux_prop(hurt)\nend\n',
}
STATES = ('IDLE', 'HIT', 'MOVE', 'SHOOT', 'SWING_HAND', 'THROW')


def png(w, h, dots):
    def part(kind, data):
        return struct.pack('>I', len(data)) + kind + data + struct.pack('>I', zlib.crc32(kind + data))
    rows = b''.join(b'\0' + b''.join(dots(x, y) for x in range(w)) for y in range(h))
    return b'\x89PNG\r\n\x1a\n' + part(b'IHDR', struct.pack('>IIBBBBB', w, h, 8, 6, 0, 0, 0)) + part(b'IDAT', zlib.compress(rows)) + part(b'IEND', b'')


def write(path, data):
    if os.path.exists(path) and open(path, 'rb').read() == data:
        return
    with open(path + f'.{os.getpid()}', 'wb') as f:
        f.write(data)
    os.replace(path + f'.{os.getpid()}', path)


def character(k, name):
    """A box with a head, a colour each: nobody's art"""
    folder = os.path.join(FOLDER, name)
    os.makedirs(folder, exist_ok=True)
    body = bytes((60 + 40 * (k % 5), 200 - 30 * (k % 5), (90 + 50 * (k // 5)) % 256, 255))

    def dot(x, y):
        x %= 48
        return body if 10 <= x < 38 and 25 <= y < 46 else b'\xf0\xd0\x30\xff' if 14 <= x < 34 and 6 <= y < 25 else bytes(4)
    files = {
        'package.toml': f'[package]\ncategory = "player"\nname = "{name}"\n'.encode() + LIMITS.get(name, b''),
        'entry.lua': b'player:load_animation("battle.animation")\n' + SCRIPTS.get(name, b'') + MADE.get(name, b''),
        'battle.animation': ''.join(f'animation state="PLAYER_{s}"\nframe x="{48 * i}" y="0" w="48" h="48" originx="24" originy="44" duration="4f"\n\n'
                                    for i, s in enumerate(STATES)).encode(),
        'battle.png': png(48 * len(STATES), 48, dot),
    }
    if name in DIVERS + OWNED[1:]:
        walk, ways = ('IDLE', 'WALK'), ('U', 'UR', 'R', 'DR', 'D', 'DL', 'L', 'UL')
        frame = 'frame x="{}" y="0" w="48" h="48" originx="24" originy="44" duration="0.1"\n'
        files.update({
            'overworld.png': files['battle.png'],
            'overworld.animation': ''.join(f'animation state="{s}_{w}"\n' + frame.format(0) + (frame.format(48) if s == 'WALK' else '') + '\n'
                                           for s in walk for w in ways).encode(),
            'mug.png': png(80, 48, lambda x, y: body if (x + y) % 9 or x < 40 else b'\x10\x10\x10\xff'),
            'mug.animation': b'animation state="IDLE"\nframe x="0" y="0" w="40" h="48" duration="0.1"\n\n'
                             b'animation state="TALK"\nframe x="0" y="0" w="40" h="48" duration="0.1"\nframe x="40" y="0" w="40" h="48" duration="0.1"\n',
            'emotions.png': png(44, 32, lambda x, y: body),
            'emotions.animation': b'animation state="DEFAULT"\nframe w="44" h="16"\n\nanimation state="SYNCHRO"\nframe y="16" w="44" h="16"\n',
        })
    def states(names, pictures):
        return '\n'.join(f'animation state="{s}"\n' + f'frame x="{48 * (i % 2)}" y="0" w="48" h="48" originx="24" originy="44" duration="3f"\n' * pictures
                         for i, s in enumerate(names)).encode()
    if name in THROWER:
        files['battle.animation'] += states(('NADO',), 2)
    if name in OWNED:
        files['battle.animation'] += states([f'PLAYER_{s}' for s in OWN_STATES], 8)
        files.update({'EX_Skills.png': png(96, 48, dot), 'EX_Skills.animation': states(SHIELDS, 6),
                      'charge.png': png(96, 48, dot), 'charge.animation': states(('CHARGING', 'CHARGED'), 2)})
    for file, data in files.items():
        write(os.path.join(folder, file), data)


def encounter(name):
    """A mob's package (OpenNetBattle's): a foe of blocks with a star for his arrow"""
    folder = os.path.join(FOLDER, name)
    os.makedirs(os.path.join(folder, 'Foe', 'gfx'), exist_ok=True)
    frame = '"\nframe duration="0.1" x="{}" y="0" w="48" h="48" originx="24" originy="44"\n'
    shown = ('IDLE_1', 'IDLE_2', 'WARP_1', 'FLINCH_1', 'STARARROW', 'MOONDANCE')
    files = {
        'entry.lua': b'function package_requires_scripts()\n  Engine.define_character("made.up", _modpath.."Foe")\nend\nfunction package_build(mob)\nend\n',
        'Foe/entry.lua': f"""local sheet = Engine.load_texture(_modpath.."foe.png")
local star = Engine.load_texture(_modpath.."gfx/stararrow.png")
function package_init(self)
  self:set_name("{name}")
  self:set_texture(sheet, true)
  anim:load(_modpath.."foe.animation")
  anim:set_state("IDLE", {{
  {{duration=10, state="IDLE_1"}},
  {{duration=4, state="IDLE_2"}},
  }})
  if rank == Rank.V1 then
    self:set_health(500)
    self.damage = 20
  elseif rank == Rank.SP then
    self:set_health(1500)
    self.damage = 100
    end
  create_stararrow(self)
end
""".encode(),
        'Foe/foe.png': png(96, 48, lambda x, y: b'\x30\xc0\xa0\xff' if 12 <= x % 48 < 36 and 8 <= y < 46 else bytes(4)),
        'Foe/foe.animation': ''.join('animation state="' + s + frame.format(48 * (i % 2)) for i, s in enumerate(shown)).encode(),
        'Foe/gfx/stararrow.png': png(48, 48, lambda x, y: b'\xf0\xe0\x20\xff' if 16 <= x < 32 and 20 <= y < 36 else bytes(4)),
        'Foe/gfx/stararrow.animation': ('animation state="0' + frame.format(0)).encode(),
    }
    for file, data in files.items():
        write(os.path.join(folder, file), data)


for number, called in enumerate(NAMES + DIVERS + ALONE + OWNED + THROWER + tuple(f'Zulu{n:02}' for n in range(23))):
    character(number, called)
encounter('Nova')

FILES = {'crosses.txt': f'folder {FOLDER}\n' + ''.join(f'{i + 1} {n}\n' for i, n in enumerate(NAMES))}
PLAYS = {'crosses.txt': f'folder {FOLDER}\n1 Alpha\n' + ''.join(f'play {n}\n' for n in DIVERS)}
LIMA = {'crosses.txt': f'folder {FOLDER}\nplay Lima\n'}
KILO = {'crosses.txt': f'folder {FOLDER}\nplay Kilo\n'}
NOVEMBER = {'crosses.txt': f'folder {FOLDER}\nplay November\n'}
BLOWS = {'crosses.txt': f'folder {FOLDER}\n1 Mike\n'}
ODD = {'crosses.txt': f'folder {FOLDER}\n1 Hotel\n2 India\n'}
CROWD = {'crosses.txt': f'folder {FOLDER}\n' + ''.join(f'play Zulu{n:02}\n' for n in range(23))}
GONE = {'crosses.txt': f'folder {FOLDER}\nplay Golf\n'}
DARK = {'crosses.txt': f'folder {FOLDER}\nplay Juliet\n'}
BASE = '--scene emu --seed 3 --run-depth 3 --dev quiet,form=1,'
OWN = ','.join(n + 'Cross' for n in NAMES)
GREGAR = 'HeatCross,ElecCross,SlashCross,EraseCross,ChargeCross'
FALZAR = 'SpoutCross,TomahawkCross,TenguCross,GroundCross,DustCross'


def charge(mask, folder, hold, hp, left, files=FILES):
    """The one Cross of `mask` put on, a button held and let go: the foe's HP after"""
    return dict(START=BASE + f'god,hp=900,crosses={mask},folder={folder}', FILES=files,
                STEPS=[('until', 'screen=map', 1200), ('repeat', 'mash A 60; wait 30', 'chat=closed'),
                       ('do', 'foes 25@42'), ('until', 'phase=custom', 1200), ('do', 'wait 60; press UP; wait 40; press A; wait 100; press A; wait 20'),
                       ('repeat', 'press START; wait 10; press A; wait 60', 'phase=fight'), ('repeat', 'wait 10', 'custom>0', 60),
                       ('expect', f'enemyhp={hp}'), ('do', f'{hold}; wait 30; shot; wait 90'), ('expect', f'enemyhp={left}')])


MANY = {
    # (a Cannon held is a burst of 80 and 10 an Attack, not the chip's 40)
    'custom-cross-chips': charge(1 << 11, 1, 'hold A 100', 130, 30),
    # (BN4's Bubbler, 20 and 10 an Attack; MegaMan's shot at the script's 16)
    'custom-cross-bubbler': dict(charge(1 << 12, 1, 'hold B 150', 130, 100), NEEDS=('bn5', 'bn4'), ROMS=('bn6', 'bn5', 'bn4')),
    'custom-cross-shot': charge(1 << 13, 1, 'hold B 150', 130, 114),
    # (Hell's Rolling: BN6's own, 10 an Attack each blow)
    'custom-cross-rolling': charge(1 << 10, 1, 'hold B 150', 130, 100),
    # (BN6's ground wave, 8 an Attack, two with his Buster +1, and 6 of poison; a Cannon held the wheel, 17 and 3
    # an Attack each of its three blows)
    'custom-cross-wave': charge(1 << 10, 1, 'hold B 150', 130, 108, ODD),
    'custom-cross-held-rolling': charge(1 << 11, 1, 'hold A 100', 130, 61, ODD),
    # (a mod's own, its tornado: 5 and 5 an Attack; nothing of it stays on the foe)
    'custom-cross-own': charge(1 << 10, 1, 'hold B 150', 130, 120, BLOWS),
    'custom-cross-earned': dict(
        START='CYBERWORLD_AUTOPILOT=1 ' + BASE + 'onehit,hp=1000 --guardian 29', NEEDS=('bn5',), FILES=FILES,
        STEPS=[('expect', 'powers=none'), ('until', 'battle=guardian', 4200), ('until', 'data=fresh|data=waiting', 4600),
               ('expect', '|'.join(f'powers={n}Cross' for n in NAMES))]),
    # (all fifteen held: Gregar's five in CROSSSELECT till another is swapped in)
    'custom-cross-forms': dict(
        START=BASE + 'god,hp=900,crosses=32767', FILES=FILES,
        STEPS=[('until', 'screen=map', 1200), ('repeat', 'mash A 60; wait 30', 'chat=closed'),
               ('repeat', 'press START; wait 60', 'screen=pet'), ('do', 'press DOWN; wait 20; ' * 4 + 'press A; wait 60'),
               ('expect', 'screen=forms'), ('expect', f'forms~five {GREGAR} spare {FALZAR},{OWN}'),
               # (the first given up for the last of the spares, the second for one of them)
               ('do', 'press A; wait 10; ' + 'press DOWN; wait 10; ' * 9 + 'shot; press A; wait 20'),
               ('expect', f'crossesfive={GREGAR[10:]},EchoCross'),
               ('do', 'press B; wait 40; press B; wait 60; press B; wait 60'), ('repeat', 'press B; wait 40', 'screen=map'),
               # (listed in HeatCross's place, the one free of the ROM's own)
               ('do', 'foes 01@52'), ('until', 'phase=custom', 1200), ('do', 'wait 60; press UP; wait 40; shot; press A; wait 100'),
               ('repeat', 'press START; wait 10; press A; wait 60', 'phase=fight'), ('repeat', 'wait 10', 'custom>0', 60),
               ('expect', 'form=EchoCross'), ('do', 'shot')]),
    # (Options' Mods page: each character's own, a Cross, one to play as and an enemy each on or off beside the others)
    'custom-mods-page': dict(
        START='--scene title', FILES=GONE,
        STEPS=[('repeat', 'press START; wait 40', 'title=menu'), ('do', 'press SELECT; wait 40; press L; wait 20; press UP; wait 12'),
               ('expect', 'line=mods'), ('do', 'press A; wait 30; shot'), ('expect', 'screen=options-mods'), ('expect', 'line=modfolder'),
               ('do', 'press DOWN; wait 8'), ('expect', 'value=Off'), ('do', 'press A; wait 20'), ('expect', 'screen=options-mod'), ('expect', 'line=modcross'), ('expect', 'value=Off'),
               ('do', 'press RIGHT; wait 8'), ('expect', 'value=On'), ('do', 'press DOWN; wait 8'), ('expect', 'line=modcharacter'), ('expect', 'value=Off'),
               ('do', 'press DOWN; wait 8'), ('expect', 'line=modenemy'), ('do', 'press A; wait 8; shot'), ('expect', 'value=On'),
               ('do', 'press DOWN; wait 8'), ('expect', 'line=modbuddy'), ('expect', 'value=Off'), ('do', 'press A; wait 8; shot'), ('expect', 'value=On'),
               ('do', 'press B; wait 20; shot'), ('expect', 'screen=options-mods'), ('expect', 'value=3 On'),
               ('do', 'press A; wait 20; press A; wait 8; press DOWN; wait 8; press A; wait 8; press DOWN; wait 8; press DOWN; wait 8; press A; wait 8; press B; wait 20; shot'), ('expect', 'value=Char Enemy'),
               ('do', 'press A; wait 20; press DOWN; wait 8; press DOWN; wait 8; press LEFT; wait 8; press B; wait 20'), ('expect', 'value=Character'),
               # (an encounter on a tab of its own, a foe or a buddy and nothing else)
               ('do', 'press R; wait 20; press DOWN; wait 8; shot'), ('expect', 'value=Off'), ('do', 'press A; wait 20'), ('expect', 'line=modenemy'), ('do', 'press DOWN; wait 8; press A; wait 8; shot'),
               ('expect', 'line=modbuddy'), ('expect', 'value=On'), ('do', 'press DOWN; wait 8'), ('expect', 'line=modenemy'), ('do', 'press B; wait 20'), ('expect', 'value=Buddy'),
               ('do', 'press L; wait 20; press B; wait 20'), ('expect', 'line=mods')]),
    # (chosen in the setup, he dives; CONTINUE and the title and back keep him, and the Cross beside him its name)
    'custom-character-run': dict(
        START='--scene setup --dev quiet', FILES=PLAYS,
        # (NAVI SELECT first: round its ends, a short row's; B from the setup back to it, A on the row too)
        STEPS=[('do', 'wait 40; shot'), ('expect', 'naviselect=MegaMan'), ('expect', 'navitab=base'), ('expect', 'naviplace=1/6'), ('do', 'press LEFT; wait 30; shot'), ('expect', 'naviselect=Golf'),
               # (its tabs by SELECT, the mods' cursor where it was; left and right on through both)
               ('expect', 'navitab=mods'), ('expect', 'naviplace=2/2'), ('do', 'press SELECT; wait 5'), ('expect', 'naviselect=MegaMan'), ('do', 'press DOWN; wait 5'), ('expect', 'naviselect=SlashMan'),
               ('do', 'press SELECT; wait 30'), ('expect', 'naviselect=Golf'), ('do', 'press SELECT; wait 5'), ('expect', 'naviselect=SlashMan'), ('do', 'press SELECT; wait 30; press RIGHT; wait 5'), ('expect', 'navitab=base'), ('do', 'press LEFT; wait 5'), ('expect', 'naviselect=Golf'),
               # (L or R the moves of the one under the cursor, which still turns there; L, R or B back)
               ('do', 'press L; wait 30; shot'), ('expect', 'naviselect=Golf'), ('expect', 'navimoves~Buster 1x1+1, '), ('do', 'press RIGHT; wait 5'), ('expect', 'navimoves=Buster 1x1+1, Charged shot 10x1+10'),
               ('do', 'press LEFT; wait 30; press B; wait 5'), ('expect', 'naviselect=Golf'), ('expect', 'navimoves=none'), ('do', 'press R; wait 20; press R; wait 5'), ('expect', 'navimoves=none'),
               ('do', 'press RIGHT; wait 5'), ('expect', 'naviselect=MegaMan'), ('do', 'press LEFT; wait 5; press LEFT; wait 5; press A; wait 10'), ('expect', 'row=foot'), ('expect', 'character=Foxtrot'),
               ('do', 'press B; wait 10'), ('expect', 'naviselect=Foxtrot'), ('do', 'press RIGHT; wait 5; press RIGHT; wait 5; press A; wait 10; press DOWN; wait 10'), ('expect', 'row=navi'), ('expect', 'character=MegaMan'),
               ('do', 'press LEFT; wait 10; press LEFT; wait 10; shot'), ('expect', 'character=Foxtrot'), ('do', 'press A; wait 10'), ('expect', 'naviselect=Foxtrot'), ('do', 'press START; wait 10'), ('expect', 'row=navi'),
               # (Programs for his forms from the start, and no Power row; MegaMan's choice his own)
               ('expect', 'form=programs'), ('do', 'press DOWN; wait 5; press DOWN; wait 5; press DOWN; wait 5'), ('expect', 'row=form'), ('do', 'shot; press DOWN; wait 5'),
               ('expect', 'row=threat'), ('do', 'press UP; wait 5; press RIGHT; wait 5'), ('expect', 'form=CROSS'),
               ('do', 'press DOWN; wait 5; shot'), ('expect', 'row=cross'), ('do', 'press UP; wait 5; press LEFT; wait 5'), ('expect', 'form=programs'),
               ('repeat', 'press START; wait 60', 'scene=emu'), ('until', 'screen=map|chat=open', 1200), ('expect', 'diver=Foxtrot')]),
    # (Golf on Full: R what his mod gives him, Form past Programs, his stats in the run, and STATUS's L and R on them)
    'custom-character-full': dict(
        START='--scene setup --dev quiet', FILES=PLAYS,
        STEPS=[('do', 'wait 40; press R; wait 20'), ('expect', 'navibuilt=none'), ('do', 'press LEFT; wait 30; shot'), ('expect', 'naviselect=Golf'),
               ('expect', f'navibuilt={GIVEN}'), ('do', 'press B; wait 5; press A; wait 10; press UP; wait 5; press UP; wait 5; press UP; wait 5'), ('expect', 'row=form'), ('expect', 'form=programs'),
               ('do', 'press RIGHT; wait 10; shot'), ('expect', 'form=full'), ('repeat', 'press START; wait 60', 'scene=emu'), ('until', 'screen=map|chat=open', 1200), ('expect', 'hp=50/50')]),
    'custom-character-full-status': dict(
        START=BASE + 'character=2,formless=2', FILES=PLAYS,
        STEPS=[('until', 'screen=map', 1200), ('repeat', 'mash A 60; wait 30', 'chat=closed'), ('expect', f'traits={GIVEN}'), ('expect', 'navistats~custom 7 mega 7 giga 0 armor 1 '),
               ('do', 'press START; wait 40; press DOWN; wait 6; press DOWN; wait 6; press DOWN; wait 6; press A; wait 60'),
               ('expect', 'screen=status'), ('do', 'press L; wait 30; shot'), ('expect', 'screen=navi-page'), ('expect', 'navimoves~Buster 1x1+1, '), ('do', 'press R; wait 20; shot'),
               ('expect', f'navibuilt={GIVEN}'), ('do', 'press B; wait 20'), ('expect', 'screen=status'), ('do', 'press B; wait 60'), ('expect', 'screen=pet')]),
    # (a Mettaur's wave, 10, takes 20 of him)
    'custom-character-full-hit': dict(
        START=BASE + 'character=2,formless=2', FILES=PLAYS,
        STEPS=[('until', 'screen=map', 1200), ('repeat', 'mash A 60; wait 30', 'chat=closed'), ('do', 'foes 01@52'), ('until', 'phase=custom', 1200),
               ('repeat', 'press START; wait 10; press A; wait 60', 'phase=fight'), ('until', 'hp!=50/50', 1200), ('expect', 'hp=30/50')]),
    # (whose DarkChips heal: none of the price, no word of one)
    'custom-character-full-dark': dict(
        START=HELD.replace('--dev ', '--dev character=1,formless=2,') + ' --talk bugfrag:600', FILES=DARK,
        STEPS=[*ARRIVE, ('expect', 'traits=DarkChips heal'), ('until', 'bugfrags=1', 900), *battle(PICK, BURN), ('expect', 'bugfrags=0'), ('expect', 'basehp=100'), ('expect', 'hp~/100'),
               ('expect', 'darktaught=none')]),
    # (as many as a folder brings: the list scrolled, round its ends, and B out of it to the title)
    'custom-character-many': dict(
        START='--scene setup --dev quiet', FILES=CROWD,
        STEPS=[('do', 'wait 40'), ('expect', 'naviplace=1/6'), ('do', 'press SELECT; wait 5'), ('expect', 'naviplace=1/23'), ('do', 'press UP; wait 30; shot'), ('expect', 'naviplace=22/23'), ('do', 'press DOWN; wait 5; press DOWN; wait 5'), ('expect', 'naviplace=4/23'),
               ('do', 'press UP; wait 5; press UP; wait 5; press LEFT; wait 30'), ('expect', 'naviplace=21/23'), ('do', 'press A; wait 20'), ('expect', 'row=foot'), ('expect', 'character=Zulu20'),
               ('do', 'press B; wait 10; press B; wait 20'), ('expect', 'title=menu')]),
    'custom-character-continue': dict(
        START=BASE + 'hp=900,character=1', FILES=PLAYS,
        STEPS=[('until', 'screen=map', 1200), ('expect', 'diver=Foxtrot'), ('expect', 'powers=none'),
               ('repeat', 'mash A 60; wait 30', 'chat=closed'), ('until', 'screen=map', 600),
               ('restart', '--scene title'), ('repeat', 'press START; wait 40', 'title=menu'), ('expect', 'cursor=continue'),
               ('repeat', 'press A; wait 40', 'scene=emu'), ('until', 'screen=map', 1200), ('expect', 'diver=Foxtrot'), ('do', 'hold DOWN 20; shot'),
               ('do', 'wait 60; press START; wait 40; press UP; press UP; press A; wait 60; press L; wait 20; press UP; wait 12'),
               ('expect', 'line=title'), ('do', 'press A; wait 12; press LEFT; wait 6; press A; wait 60'), ('expect', 'title=menu'),
               ('repeat', 'press A; wait 40', 'scene=emu'), ('until', 'screen=map', 1200),
               ('expect', 'diver=Foxtrot'), ('expect', 'powers=none')]),
    # (a run on Programs: ToadMan, who gives MegaMan one, has a second draft of programs in his Guardian Data)
    'custom-character-programs': dict(
        START='CYBERWORLD_AUTOPILOT=1 --scene emu --seed 3 --run-depth 3 --dev onehit,quiet,hp=1000,character=1,formless=1', FILES=PLAYS,
        STEPS=[('until', 'battle=guardian', 4200), ('until', 'pick=draft', 6000), ('expect', 'pickagain=no'), ('do', 'shot'),
               ('expect', 'data=waiting|data=fresh|data=opening'), ('until', 'pickagain=yes', 2000), ('expect', 'pick=draft'), ('do', 'wait 20; shot'),
               ('until', 'data=taken', 2000), ('expect', 'powers=none')]),
    # (and ProtoMan's netbattle won, a program where MegaMan gets his power)
    'custom-character-netbattle': dict(
        START='CYBERWORLD_STATE_POS=1 --scene emu --seed 1 --run-depth 8 --dev onehit,god,hp=900,character=1,formless=1,duels=2 --talk duel:700', FILES=PLAYS,
        STEPS=[('until', 'duel=waiting', 1200), ('until', 'chat=open', 1200), ('repeat', 'press A; wait 30', 'screen=duel', 30), ('do', 'press LEFT; wait 5; press A; wait 30'),
               ('until', 'phase=custom', 1200), ('expect', 'rung=2'), ('repeat', 'press START; wait 10; press A; wait 60', 'phase=fight'), ('do', 'wait 320'),
               ('repeat', 'mash B 40; press UP; mash B 40; press DOWN; mash B 40; press DOWN; mash B 40; press UP', 'phase=results', 30),
               ('repeat', 'press A; wait 20', 'screen=map', 40), ('repeat', 'wait 10', 'duel=fought', 60), ('expect', 'verdict=beat'),
               ('until', 'duelprogram>0', 600), *[('do', 'press A; wait 30; shot')] * 12, ('repeat', 'press A; wait 30', 'chat=closed', 20), ('expect', 'powers=none')]),
    # (his gun's charged shot, 10 an Attack; his shield raised on B and Left, B again and it goes through the foe there and back,
    # 20 each; a Sword held, his three slashes and the charged one: 30 each and 150; the same broken off
    # by a step)
    'custom-character-own-moves': dict(
        START=BASE + 'god,hp=900,character=1', FILES=KILO,
        STEPS=[('until', 'screen=map', 1200), ('repeat', 'mash A 60; wait 30', 'chat=closed'), ('do', 'foes 28@42'), ('until', 'phase=custom', 1200),
               ('do', 'wait 60; press RIGHT; wait 5; press A; wait 10'), ('repeat', 'press START; wait 10; press A; wait 60', 'phase=fight'),
               ('repeat', 'wait 10', 'custom>0', 60), ('expect', 'enemyhp=260'), ('do', 'hold A 70; shot; wait 20; shot; wait 90; shot'), ('expect', 'enemyhp=20')]),
    # (from the top row at a foe in the bottom one: the last slash alone, which takes the column)
    # (a Sword held: from his place two columns off he is up to the foe with it, and back)
    'custom-character-chip-step': dict(
        START=BASE + 'god,hp=900,character=1,folder=71', FILES=NOVEMBER,
        STEPS=[('until', 'screen=map', 1200), ('repeat', 'mash A 60; wait 30', 'chat=closed'), ('do', 'foes 28@52'), ('until', 'phase=custom', 1200),
               ('do', 'wait 60; press RIGHT; wait 5; press A; wait 10'), ('repeat', 'press START; wait 10; press A; wait 60', 'phase=fight'), ('repeat', 'wait 10', 'custom>0', 60), ('do', 'status freeze 900; wait 20'),
               ('expect', 'enemyhp=260'), ('do', 'hold A 60; wait 90; shot'), ('expect', 'enemyhp=180')]),
    # (B and back: struck, he was a decoy, and his shuriken comes down on who did it for 10, where six plain shots are 6)
    'custom-character-antidamage': dict(
        START=BASE + 'hp=900,character=1', FILES=NOVEMBER,
        STEPS=[('until', 'screen=map', 1200), ('repeat', 'mash A 60; wait 30', 'chat=closed'), ('do', 'foes 01@42'), ('until', 'phase=custom', 1200),
               ('do', 'wait 60; press START; wait 10; press A'), ('until', 'phase=fight', 600), ('repeat', 'wait 10', 'custom>0', 60), ('expect', 'enemyhp=40'),
               ('repeat', 'hold LEFT+B 6; wait 100', 'enemyhp<33', 7), ('do', 'shot')]),
    'custom-character-own-lifesword': dict(   # (the row below him, two columns on as the last slash lands: it alone)
        START=BASE + 'god,hp=900,character=1', FILES=KILO,
        STEPS=[('until', 'screen=map', 1200), ('repeat', 'mash A 60; wait 30', 'chat=closed'), ('do', 'foes 28@53'), ('until', 'phase=custom', 1200),
               ('do', 'wait 60; press RIGHT; wait 5; press A; wait 10'), ('repeat', 'press START; wait 10; press A; wait 60', 'phase=fight'),
               ('repeat', 'wait 10', 'custom>0', 60), ('expect', 'enemyhp=260'), ('do', 'hold A 70; shot; wait 20; shot; wait 90; shot'), ('expect', 'enemyhp=110')]),
    'custom-character-own-wide': dict(   # (the row below him, rolling into the column before him for the last two of the three)
        START=BASE + 'god,hp=900,character=1', FILES=KILO,
        STEPS=[('until', 'screen=map', 1200), ('repeat', 'mash A 60; wait 30', 'chat=closed'), ('do', 'foes 28@43'), ('until', 'phase=custom', 1200),
               ('do', 'wait 60; press RIGHT; wait 5; press A; wait 10'), ('repeat', 'press START; wait 10; press A; wait 60', 'phase=fight'),
               ('repeat', 'wait 10', 'custom>0', 60), ('expect', 'enemyhp=260'), ('do', 'hold A 70; shot; wait 20; shot; wait 90; shot'), ('expect', 'enemyhp=50')]),
    'custom-character-own-no-further': dict(   # (two rows below: none)
        START=BASE + 'god,hp=900,character=1', FILES=KILO,
        STEPS=[('until', 'screen=map', 1200), ('repeat', 'mash A 60; wait 30', 'chat=closed'), ('do', 'foes 28@43'), ('until', 'phase=custom', 1200),
               ('do', 'wait 60; press RIGHT; wait 5; press A; wait 10'), ('repeat', 'press START; wait 10; press A; wait 60', 'phase=fight'),
               ('repeat', 'wait 10', 'custom>0', 60), ('expect', 'enemyhp=260'), ('do', 'press UP; wait 15; hold A 70; shot; wait 20; shot; wait 90; shot'), ('expect', 'enemyhp=260')]),
    'custom-character-own-counters': dict(   # (a Mettaur struck as it swings: Full Synchro, as by a sword chip)
        START=BASE + 'god,hp=900,character=1', FILES=KILO,
        STEPS=[('until', 'screen=map', 1200), ('repeat', 'mash A 60; wait 30', 'chat=closed'), ('do', 'foes 01@42'), ('until', 'phase=custom', 1200),
               ('do', 'wait 60; press RIGHT; wait 5; press A; wait 10'), ('repeat', 'press START; wait 10; press A; wait 60', 'phase=fight'),
               ('repeat', 'wait 10', 'custom>0', 60), ('do', 'wait 280; hold A 70; wait 20; shot'), ('until', 'phase=results', 600),
               ('repeat', 'press A; wait 40', 'doing=map', 20), ('expect', 'emblems~[In sync]')]),
    'custom-character-own-too-soon': dict(   # (... and a little sooner)
        START=BASE + 'god,hp=900,character=1', FILES=KILO,
        STEPS=[('until', 'screen=map', 1200), ('repeat', 'mash A 60; wait 30', 'chat=closed'), ('do', 'foes 01@42'), ('until', 'phase=custom', 1200),
               ('do', 'wait 60; press RIGHT; wait 5; press A; wait 10'), ('repeat', 'press START; wait 10; press A; wait 60', 'phase=fight'),
               ('repeat', 'wait 10', 'custom>0', 60), ('do', 'wait 260; hold A 70; wait 20; shot'), ('until', 'phase=results', 600),
               ('repeat', 'press A; wait 40', 'doing=map', 20), ('expect', 'emblems!~[In sync]')]),
    'custom-character-own-last-counters': dict(   # (the last slash alone, as in own-lifesword, on a Catack about to roll)
        START=BASE + 'god,hp=900,character=1', FILES=KILO,
        STEPS=[('until', 'screen=map', 1200), ('repeat', 'mash A 60; wait 30', 'chat=closed'), ('do', 'foes 28@53'), ('until', 'phase=custom', 1200),
               ('do', 'wait 60; press RIGHT; wait 5; press A; wait 10'), ('repeat', 'press START; wait 10; press A; wait 60', 'phase=fight'),
               ('repeat', 'wait 10', 'custom>0', 60), ('do', 'wait 7; hold A 70; wait 90; wipe'), ('until', 'phase=results', 600),
               ('repeat', 'press A; wait 40', 'doing=map', 20), ('expect', 'emblems~[In sync]')]),
    'custom-character-own-shield': dict(
        START=BASE + 'god,hp=900,character=1', FILES=KILO,
        STEPS=[('until', 'screen=map', 1200), ('repeat', 'mash A 60; wait 30', 'chat=closed'), ('do', 'foes 25@42'), ('until', 'phase=custom', 1200),
               ('do', 'wait 60'), ('repeat', 'press START; wait 10; press A; wait 60', 'phase=fight'), ('repeat', 'wait 10', 'custom>0', 60), ('expect', 'enemyhp=130'),
               ('do', 'hold B 3; hold B+LEFT 10; shot; hold LEFT 6; hold B+LEFT 3; hold LEFT 20; shot; wait 90; shot'), ('expect', 'enemyhp=90')]),
    'custom-character-own-shield-back-first': dict(
        START=BASE + 'god,hp=900,character=1,program=9', FILES=KILO,   # (back before B, B let go within the step; Reflect put in)
        STEPS=[('until', 'screen=map', 1200), ('repeat', 'mash A 60; wait 30', 'chat=closed'), ('do', 'foes 25@42'), ('until', 'phase=custom', 1200),
               ('do', 'wait 60'), ('repeat', 'press START; wait 10; press A; wait 60', 'phase=fight'), ('repeat', 'wait 10', 'custom>0', 60), ('expect', 'enemyhp=130'),
               ('do', 'hold LEFT 2; hold LEFT+B 5; wait 20; shot; hold B 3; wait 110; shot'), ('expect', 'enemyhp=90'),
               ('do', 'hold LEFT 12; hold LEFT+B 2; wait 16; shot; hold B 3; wait 110; shot'), ('expect', 'enemyhp=50')]),
    'custom-character-own-shield-hacks': dict(
        START=BASE + 'god,hp=900,character=1,bleft=140', FILES=KILO,   # (a hack's own shield on B and Left from the start, as Black Ace's: his, thrown)
        STEPS=[('until', 'screen=map', 1200), ('repeat', 'mash A 60; wait 30', 'chat=closed'), ('do', 'foes 25@42'), ('until', 'phase=custom', 1200),
               ('do', 'wait 60'), ('repeat', 'press START; wait 10; press A; wait 60', 'phase=fight'), ('repeat', 'wait 10', 'custom>0', 60), ('expect', 'enemyhp=130'),
               ('do', 'hold B 3; hold B+LEFT 10; shot; hold LEFT 6; hold B+LEFT 3; hold LEFT 20; shot; wait 90; shot'), ('expect', 'enemyhp=90')]),
    'custom-character-own-gun': dict(
        START=BASE + 'god,hp=900,character=1', FILES=KILO,
        STEPS=[('until', 'screen=map', 1200), ('repeat', 'mash A 60; wait 30', 'chat=closed'), ('do', 'foes 25@42'), ('until', 'phase=custom', 1200),
               ('do', 'wait 60'), ('repeat', 'press START; wait 10; press A; wait 60', 'phase=fight'), ('repeat', 'wait 10', 'custom>0', 60), ('expect', 'enemyhp=130'),
               ('do', 'hold B 150; shot; wait 60'), ('expect', 'enemyhp=120')]),
    'custom-character-own-broken-off': dict(
        START=BASE + 'god,hp=900,character=1', FILES=KILO,
        STEPS=[('until', 'screen=map', 1200), ('repeat', 'mash A 60; wait 30', 'chat=closed'), ('do', 'foes 25@42'), ('until', 'phase=custom', 1200),
               ('do', 'wait 60; press RIGHT; wait 5; press A; wait 10'), ('repeat', 'press START; wait 10; press A; wait 60', 'phase=fight'),
               ('repeat', 'wait 10', 'custom>0', 60), ('expect', 'enemyhp=130'), ('do', 'hold A 70; wait 20; press DOWN; wait 120; shot'),
               ('expect', 'enemyhp>60'), ('expect', 'enemyhp<130')]),
    # (his own charged attack, Hell's Rolling: 10 an Attack each blow)
    'custom-character-charge': dict(
        START=BASE + 'god,hp=900,character=1', FILES=PLAYS,
        STEPS=[('until', 'screen=map', 1200), ('repeat', 'mash A 60; wait 30', 'chat=closed'), ('do', 'foes 25@42'), ('until', 'phase=custom', 1200),
               ('repeat', 'press START; wait 10; press A; wait 60', 'phase=fight'), ('repeat', 'wait 10', 'custom>0', 60),
               ('expect', 'enemyhp=130'), ('do', 'hold B 150; wait 30; shot; wait 90'), ('expect', 'enemyhp=100')]),
}
