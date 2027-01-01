"""The player's own Crosses (docs/game/meta/custom-crosses.md) from made-up
Hub OS characters, all five that can be on at once: they join the ten and
take none of theirs. A Navi with no Cross of his own (BN5's ToadMan) gives
one of them; FORMS lists them after the ROM's own, the spares scrolled
past five; CROSSSELECT offers the five chosen, the ROM's own beside them,
and MegaMan crosses into one, its own art put in one of the unlisted
Crosses' places."""

import os
import struct
import zlib

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
FOLDER = os.path.join(ROOT, '.build', 'custom-crosses')
NAMES = ('Alpha', 'Bravo', 'Carol', 'Delta', 'Echo')
# (what each says of its charges: crossmod_moves.c reads the words)
SCRIPTS = {
    'Alpha': b'player.charged_attack_func = function() return card("x.HelzRoln") end\n',
    'Carol': b'local bub = from_package("x.Bubbler")\nplayer.charged_attack_func = function() return card(player, bub) end\n',
    'Delta': b'player.charged_attack_func = function()\n return Buster.new(player, true, player:attack_level() * 16)\nend\n',
    'Bravo': b'require("x/cannon.lua") require("x/sword.lua")\nplayer.charged_card_func = function(self, c)\n'
             b'if c.element == Element.None then return cannon() elseif c.element == Element.Sword then return sword() end end\n',
}
STATES = ('IDLE', 'HIT', 'MOVE', 'SHOOT', 'SWING_HAND', 'THROW')


def png(w, h, dots):
    def part(kind, data):
        return struct.pack('>I', len(data)) + kind + data + struct.pack('>I', zlib.crc32(kind + data))
    rows = b''.join(b'\0' + b''.join(dots(x, y) for x in range(w)) for y in range(h))
    return b'\x89PNG\r\n\x1a\n' + part(b'IHDR', struct.pack('>IIBBBBB', w, h, 8, 6, 0, 0, 0)) + part(b'IDAT', zlib.compress(rows)) + part(b'IEND', b'')


def character(k, name):
    """A box with a head, a colour each: nobody's art"""
    folder = os.path.join(FOLDER, name)
    os.makedirs(folder, exist_ok=True)
    body = bytes((60 + 40 * k, 200 - 30 * k, 90, 255))

    def dot(x, y):
        x %= 48
        return body if 10 <= x < 38 and 25 <= y < 46 else b'\xf0\xd0\x30\xff' if 14 <= x < 34 and 6 <= y < 25 else bytes(4)
    files = {
        'package.toml': f'[package]\ncategory = "player"\nname = "{name}"\n'.encode(),
        'entry.lua': b'player:load_animation("battle.animation")\n' + SCRIPTS.get(name, b''),
        'battle.animation': ''.join(f'animation state="PLAYER_{s}"\nframe x="{48 * i}" y="0" w="48" h="48" originx="24" originy="44" duration="4f"\n\n'
                                    for i, s in enumerate(STATES)).encode(),
        'battle.png': png(48 * len(STATES), 48, dot),
    }
    for file, data in files.items():
        path = os.path.join(folder, file)
        if os.path.exists(path) and open(path, 'rb').read() == data:
            continue
        with open(path + f'.{os.getpid()}', 'wb') as f:
            f.write(data)
        os.replace(path + f'.{os.getpid()}', path)


for number, called in enumerate(NAMES):
    character(number, called)

FILES = {'crosses.txt': f'folder {FOLDER}\n' + ''.join(f'{i + 1} {n}\n' for i, n in enumerate(NAMES))}
BASE = '--scene emu --seed 3 --run-depth 3 --dev quiet,form=1,'
OWN = ','.join(n + 'Cross' for n in NAMES)
GREGAR = 'HeatCross,ElecCross,SlashCross,EraseCross,ChargeCross'
FALZAR = 'SpoutCross,TomahawkCross,TenguCross,GroundCross,DustCross'


def charge(mask, folder, hold, hp, left):
    """The one Cross of `mask` put on, a button held and let go: the foe's HP after"""
    return dict(START=BASE + f'god,hp=900,crosses={mask},folder={folder}', FILES=FILES,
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
}
