"""The folder editor by touch, on the second screen (docs/engine/second-screen.md,
The folder by touch): chips taken by a tap and carried from one list to the
other, the pack's pages turned, all of it done by BN6 with its own keys. Its
folder, its limits and its messages stay BN6's, and a finger that takes
nothing leaves the editor as it was."""
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from lab_operator import ARRIVE, FIELD  # noqa: E402

# As the 3DS runs it: the core on a thread of its own, the second screen drawn at its pace into memory it keeps
AS_3DS = 'CYBERWORLD_EMU_THREAD=1 CYBERWORLD_SECOND_KEPT=1 '
THOR, DS = '413x360', '320x240'   # an AYN Thor's picture of the second screen, the 3DS's
# Where the panel has its chips in either (second_folder.c): so many to a row, a place's size, its picture's middle, the first of
# the folder's and of the pack's, and the arrows
PLACES = {THOR: dict(row=10, w=40, h=47, mid=18, x=6, folder=61, pack=261, back=(334, 232), next=(382, 232)),
          DS: dict(row=15, w=20, h=29, mid=9, x=10, folder=60, pack=175, back=(238, 147), next=(286, 147))}

# The folder every run starts with (five Cannon A first here, `CANNONS`) and the pack's first ninety chips, a copy each
FOLDER = '1A 1A 1B 1B 4* 4* 5D 5D 5D 54B 54B 54L 54L 71S 71S 71S 71S 72S 72S 175* 89* 89* 154A 154A 154L 154L 163S 192* 192* 184*'
CANNONS = 'chip 1 A 5; wait 5'


def start(size=THOR, pack=90):
    return f'--scene town --seed 2 --dev pack={pack} --second-size {size}'


def editor(before='wait 1'):
    """The editor open on the run's folder, from Lan's PET"""
    return [('do', 'wait 40; mash A 460; wait 30; ' + before + '; press START; wait 40; press A; wait 60'), ('expect', 'screen=folders'),
            ('repeat', 'press A; wait 40', 'screen=folder-edit'), ('until', 'editor=takes', 200), ('do', 'wait 10')]


def at(where, size=THOR):
    """The middle of a place: 'pack 3', 'folder 12', 'next' (an arrow), or a pixel"""
    p = PLACES[size]
    if isinstance(where, tuple):
        return where
    side, _, i = where.partition(' ')
    if not i:
        return p[side]
    row, col = divmod(int(i), p['row'])
    return p['x'] + col * p['w'] + p['w'] // 2, p[side] + row * p['h'] + p['mid']


def tap(where, size=THOR, wait=40):
    return 'do', 'stap {} {}; wait {}'.format(*at(where, size), wait)


def slide(*places, size=THOR, end='tap'):
    """A finger put down on the first and slid to the next ones, let go there, or `cancel`led: gone with no tap; or it `stays`"""
    points = [at(p, size) for p in places]
    out = ['sfinger {} {} 3'.format(*points[0])]
    for (ax, ay), (bx, by) in zip(points, points[1:]):
        out += [f'sfinger {ax + (bx - ax) * k // 5} {ay + (by - ay) * k // 5} 2' for k in range(1, 6)]
    out.append('wait 20')
    lets_go = {'tap': ['stap {} {} 2'.format(*points[-1])], 'cancel': ['sfinger off'], 'stays': []}
    return 'do', '; '.join(out + lets_go[end] + ['wait 60'])


def folder(change=None):
    """FOLDER as the state writes it, with the places of `change` as they are now"""
    chips = FOLDER.split()
    for i, chip in (change or {}).items():
        chips[i] = chip
    return 'editchips=' + ' '.join(chips)


NOTHING_HELD, IN_EDITOR = ('expect', 'editheld=none'), ('expect', 'editor=takes')
SHOWN = ('expect', 'editpanel=current')


def taps(size):
    return [
        *editor(), ('expect', folder()), SHOWN,
        tap('pack 3', size), ('expect', 'editheld=pack 3'), ('expect', 'editside=pack'),            # marked, as A marks it
        tap('folder 12', size, 60), ('expect', folder({12: '4*'})), NOTHING_HELD, SHOWN,             # ... and changed for the one tapped next
        ('expect', 'editpacked~3Rx1 54Lx1 5Bx1'),
        tap('folder 0', size), ('expect', 'editheld=folder 0'),
        tap('folder 1', size, 60), ('expect', 'editheld=folder 1'), ('expect', folder({12: '4*'})),  # another of its own list: the mark goes there, no two change places
        tap('folder 1', size, 60), ('expect', folder({12: '4*', 1: '-'})), NOTHING_HELD, SHOWN,      # ... again: to the pack
        tap('pack 6', size), tap('pack 6', size, 60), ('expect', folder({12: '4*', 1: '7A'})),       # ... and one of the pack's into the place left
        ('expect', 'editpacked!~7Ax'), SHOWN, IN_EDITOR,
        ('keep', 'editchips'), ('repeat', 'press B; wait 40', 'screen=town'),                        # (BN6 writes the folder as its editor is left)
        ('do', 'press START; wait 40; press A; wait 60'), ('repeat', 'press A; wait 40', 'screen=folder-edit'), ('until', 'editor=takes', 200), ('same', 'editchips'),
    ]


def carry(size):
    return [
        *editor(),
        slide('pack 4', (at('pack 4', size)[0], at('folder 7', size)[1]), 'folder 7', size=size), ('expect', folder({7: '5B'})), NOTHING_HELD, SHOWN,
        slide('folder 20', (at('folder 20', size)[0], at('pack 8', size)[1]), 'pack 8', size=size), ('expect', folder({7: '5B', 20: '9L'})), SHOWN,
        ('expect', 'editpacked~8Vx1 89*x1'),
        slide('folder 2', 'folder 15', size=size), ('expect', folder({7: '5B', 20: '9L'})), NOTHING_HELD,   # one of its own list is no place for it
        slide('folder 2', 'pack 2', 'folder 2', size=size), ('expect', 'editheld=folder 2'),               # ... its own is: marked, as by a tap
        slide('folder 9', 'pack 2', size=size, end='cancel'), NOTHING_HELD, ('expect', folder({7: '5B', 20: '9L'})),   # (Android took the finger away)
        ('expect', 'editcarried=none'), IN_EDITOR,
    ]


MANY = {
    'taps': dict(START=start(), STEPS=taps(THOR),
                 GUARDS="In the folder editor a tap marks a chip and changes it for the marked one of the other list, a second on it sends it across; the run's folder is the edited one"),
    'taps-3ds': dict(START=AS_3DS + start(DS), STEPS=[*taps(DS), ('expect', 'drawwaits=0')], GUARDS="The same on the 3DS's 320 x 240, no read of the game while drawing"),
    'carry': dict(START=start(), STEPS=carry(THOR), GUARDS="A chip carried with the finger to one of the other list changes places with it; dropped elsewhere nothing changed"),
    'carry-3ds': dict(START=AS_3DS + start(DS), STEPS=carry(DS), GUARDS="The same on the 3DS's 320 x 240"),
    'blank': dict(START=start(), GUARDS="A folder's chip dropped in the pack's room leaves its place empty, one of the pack's dropped there fills it", STEPS=[
        *editor(), slide('folder 5', 'next', (200, 250)), ('expect', folder({5: '-'})), SHOWN,
        tap('folder 5'), tap('pack 0', wait=60), ('expect', folder({5: '1A'})), NOTHING_HELD,      # an empty place tapped first takes the chip tapped next
        slide('folder 6', (200, 250)), ('expect', folder({5: '1A', 6: '-'})),
        slide('pack 0', (at('pack 0')[0], at('folder 6')[1]), 'folder 6'), ('expect', folder({5: '1A', 6: '2L'})), SHOWN]),
    'pages': dict(START=start(), GUARDS="The pack's pages turned by its arrows and by a slide, BN6's cursor left where it is; its own page change brings the panel's along", STEPS=[
        *editor(), ('expect', 'editpage=1/5'), tap('next'), tap('next'), ('expect', 'editpage=3/5'), tap('back'), ('expect', 'editpage=2/5'),
        slide('pack 8', 'pack 1'), ('expect', 'editpage=3/5'), slide('pack 1', 'pack 8'), slide('pack 1', 'pack 8'), ('expect', 'editpage=1/5'),
        slide('pack 1', 'pack 8'), ('expect', 'editpage=1/5'), slide('pack 5', (at('pack 5')[0] - 30, at('pack 5')[1])), ('expect', 'editpage=1/5'),   # none before the first; a short one goes back
        ('expect', 'editfolder=0'), ('expect', 'editpack=0'), ('expect', 'editside=folder'), NOTHING_HELD, ('expect', folder()), SHOWN,
        tap('next'), tap('next'), tap('next'), tap('next'), ('expect', 'editpage=5/5'),
        ('do', 'press RIGHT; wait 30'), ('expect', 'editpage=1/5'),                                # the player's own way there
        ('do', 'press R; wait 10; press R; wait 10; press R; wait 20'), ('expect', 'editpack=21'), ('expect', 'editpage=2/5'),
        tap('next'), ('do', 'wait 60'), ('expect', 'editpage=3/5'),                                # ... and it stays where a finger turned it
        slide('pack 2', at('folder 12'), 'folder 3'), ('expect', folder({3: '43A'})), ('expect', 'editpage=3/5')]),
    'look': dict(START=start(), GUARDS="A finger that rests on a chip has BN6's cursor there, its card on the top screen, and takes nothing", STEPS=[
        *editor(), ('do', 'sfinger {} {} 60'.format(*at('pack 14'))), ('expect', 'editside=pack'), ('expect', 'editpack=14'), NOTHING_HELD,
        ('do', 'sfinger off; wait 20'), NOTHING_HELD, ('expect', 'editpack=14'),
        ('do', 'sfinger {0} {1} 60; stap {0} {1} 2; wait 40'.format(*at('folder 25'))), ('expect', 'editfolder=25'), NOTHING_HELD, ('expect', folder())]),
    'refused': dict(START=start(), GUARDS="A sixth Cannon is refused by BN6's own message; a tap pages it, and nothing asked behind it is done", STEPS=[
        *editor(CANNONS), ('expect', 'editchips~1A 1A 1A 1A 1A 4*'), ('keep', 'editchips'),
        tap('pack 0'), tap('folder 7', wait=10), tap('folder 8'), ('until', 'editor=message', 60), ('same', 'editchips'), NOTHING_HELD,
        ('repeat', 'stap 60 230; wait 40', 'editor=takes', 4), NOTHING_HELD, ('same', 'editchips'), SHOWN,
        slide('pack 0', at('folder 12'), 'folder 7'), ('expect', 'editor=message'), ('expect', 'editcarried=none'), ('same', 'editchips')]),
    'menus': dict(START=start(), GUARDS="With the sort menu or SELECT's up a tap closes it and marks its chip; asked for the Regular chip, a tap on one of the folder's is the answer", STEPS=[
        *editor(), ('do', 'press START; wait 30'), ('expect', 'editor=menu'), tap('folder 3', wait=60), IN_EDITOR, ('expect', 'editheld=folder 3'),
        ('do', 'press B; wait 20'), NOTHING_HELD, ('do', 'press SELECT; wait 60'), ('expect', 'editor=menu'), tap('pack 2', wait=120), IN_EDITOR, ('expect', 'editheld=pack 2'),
        ('do', 'press B; wait 20; press LEFT; wait 30; press SELECT; wait 60; press A; wait 100'), ('expect', 'editor=prompt'),
        tap('folder 5', wait=140), ('expect', 'editor=message'), ('expect', 'editregular=5'), ('expect', 'editfolder=5'),   # (AirShot: 4 MB, the Regular Memory's most)
        ('repeat', 'stap 60 230; wait 40', 'editor=takes', 4), NOTHING_HELD, SHOWN, ('expect', folder())]),
    'tags': dict(START=f'layer --seed 15 --net-biome 0 --dev god,quiet,pack=90,duels=1 --second-size {THOR}',   # (the TagChips come with Chaud's first clearance)
                 GUARDS="BN6 asks for two TagChips: a tap on each is the answer, a finger on the pack is none", STEPS=[
        ('do', 'press START; wait 40; press A; wait 60'), ('repeat', 'press A; wait 40', 'screen=folder-edit'), ('until', 'editor=takes', 200),
        ('do', 'press SELECT; wait 60; press DOWN; wait 10; press A; wait 100'), ('expect', 'editor=prompt'), tap('pack 5', wait=60), ('expect', 'editor=asks'),
        tap('pack 5'), slide('pack 2', at('folder 12'), 'folder 3'), ('expect', 'editor=asks'), NOTHING_HELD, tap('folder 4', wait=140), ('expect', 'edittags=4 -1'),
        tap('folder 5', wait=140), ('expect', 'edittags=4 5'), ('repeat', 'stap 60 230; wait 40', 'editor=takes', 4), SHOWN, ('expect', folder())]),
    'nothing-taken': dict(START=start(), GUARDS="Taps beside the chips never leave the editor, and the player's own key ends what the finger began", STEPS=[
        *editor(), tap((200, 55)), tap((60, 215)), tap((60, 215)), IN_EDITOR, NOTHING_HELD,                       # (B with nothing marked would leave)
        tap('folder 4'), ('expect', 'editheld=folder 4'), tap((60, 215)), NOTHING_HELD, IN_EDITOR,
        tap('next'), tap('next'), tap('next'), tap('pack 19', wait=2), ('do', 'press DOWN; wait 60'), NOTHING_HELD, ('expect', folder())]),
    'folders': dict(START=start(), GUARDS="On the folders' list the finger turns the pack's page and no more", STEPS=[
        ('do', 'wait 40; mash A 460; wait 30; press START; wait 40; press A; wait 60'), ('expect', 'screen=folders'), ('keep', 'folder'),
        tap('next'), tap('folder 0'), tap('pack 0'), slide('pack 3', 'folder 3'), ('expect', 'screen=folders'), ('same', 'folder')]),
    'lab': dict(START=f'--scene home --run-depth 7 --seed 3 --dev lab,god --second-size {THOR}', NEEDS=('bn4', 'bn5'),
                GUARDS="The Battle Lab's folder editor takes the finger too, and its edits stay in the visit", STEPS=[
        *ARRIVE, ('keep', 'folder'), *FIELD, ('do', 'press A; wait 140'), ('expect', 'screen=folder-edit'), ('expect', 'editor=takes'), SHOWN,
        tap('folder 0'), tap('folder 0', wait=60), ('expect', 'editchips~- '), NOTHING_HELD, tap('pack 2'), tap('pack 2', wait=60), ('expect', 'editchips!~- '), SHOWN]),
    'buttons': dict(START=start(), GUARDS="A swap by the buttons is on the panel at once, before BN6 has the folder written", STEPS=[
        *editor(), ('do', 'press A; wait 30; press RIGHT; wait 30; press DOWN; press A; wait 30'), ('expect', folder({0: '2L'})), SHOWN]),
}
