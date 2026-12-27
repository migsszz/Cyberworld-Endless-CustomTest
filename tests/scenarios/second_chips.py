"""The chip window on the second screen (Options' Chip select;
docs/engine/second-screen.md, The chip window below): on the main screen as
the game comes, and where there is no second one; below where the player
said so, and a finger takes there what it taps, by BN6's own keys."""

ON = {'settings.ini': 'chip_select = second\n'}
# As the 3DS runs it: the core on a thread of its own, the second screen drawn at its pace into memory it keeps
AS_3DS = 'CYBERWORLD_EMU_THREAD=1 CYBERWORLD_SECOND_KEPT=1 '
# (the window at rest is drawn as its cursor blinks, every eighth frame: some frame has had none for six)
AT_REST = ('repeat', 'wait 3', 'secondstill>=6', 12)
THOR, DS = '413x360', '320x240'   # an AYN Thor's picture of the second screen, the 3DS's


def start(size=THOR, dev=''):
    # (a run's first layer, MegaMan free, and HP to stand a Mettaur)
    return f'layer --seed 15 --net-biome 0 --dev god,quiet,hp=2000,settings{dev}' + (f' --second-size {size}' if size else '')


# A finger on the window, at its own pixels: it stands at (7, 31) of the Thor's picture, twice its size, and at (7, 29) of the 3DS's
def at(p, size=THOR):
    k, top = (2, 31) if size == THOR else (1, 29)
    return f'{7 + k * p[0]} {top + k * p[1]}'


def tap(p, size=THOR):
    return ('do', f'stap {at(p, size)}; wait 40')


def slot(i):
    return 16 + 16 * (i % 5), 114 + 24 * (i // 5)


def pick(k):
    return 104, 34 + 16 * k


def row(r):
    return 40, 16 + 16 * r


OK, EMBLEM, TAB = (104, 122), (104, 146), (40, 94)
CANNONS = 'chip 1 A 30; '   # (a folder of one chip in one code: every one can be picked)


def screen(where='second', folder=CANNONS):
    """A battle's first Custom screen open, the window on that screen"""
    return [('do', folder + 'foes 01@52'), ('until', 'phase=custom', 1200), ('until', f'chipwindow={where}', 200), ('do', 'wait 60'),
            ('expect', f'chipwindow={where}'), ('expect', 'handpicks=0')]


def taps(size):
    return [
        *screen(),
        tap(slot(1), size), ('expect', 'handpicks=1'), ('expect', 'chipcursor=1'),
        tap(slot(3), size), ('expect', 'handpicks=2'), ('expect', 'chipcursor=3'),
        tap(slot(1), size), ('expect', 'handpicks=0'),            # ... given back, with the one picked after it
        ('do', f'sfinger {at(slot(4), size)} 45; sfinger off; wait 20'),
        ('expect', 'chipcursor=4'), ('expect', 'handpicks=0'),    # a finger held has only looked
        ('do', f'sfinger {at(slot(0), size)} 14; sfinger {at(slot(2), size)} 14; sfinger off; wait 20'),
        ('expect', 'chipcursor=2'), ('expect', 'handpicks=0'),    # ... and one slid along the hand
        tap(slot(0), size), tap(slot(2), size), ('expect', 'handpicks=2'),
        tap(pick(1), size), ('expect', 'handpicks=1'),            # a pick given back where it stands among the picks
        tap(OK, size), ('until', 'phase=fight', 900), ('expect', 'hand=1'),
    ]


def soul(number, bits, chips, steps):
    """The Soul's own Custom screen, its button in the hand's last two
    places: united by taps on the first, the next opened with L"""
    return dict(START=start(dev=f',souls={bits:#x}'), FILES=ON, NEEDS=('bn5',), STEPS=[
        *screen(folder=chips), ('do', 'press A; wait 40'), ('expect', 'unite=lit'), ('expect', f'unitesoul={number}'),
        tap(EMBLEM), ('until', 'unite=chosen', 600), ('do', 'wait 60'), tap(OK), ('until', f'united={number}', 900),
        ('until', 'custom>=100', 1500), ('do', 'press L'), ('until', 'chipwindow=second', 300), ('do', 'wait 60'), *steps])


MANY = {
    'taps': dict(START=start(), FILES=ON, STEPS=taps(THOR),
                 GUARDS="Taps on the chip window below pick chips, give one back with those after it, and take OK; a finger held or slid has only looked"),
    'taps-3ds': dict(START=start(DS), FILES=ON, STEPS=taps(DS), GUARDS="The same on the 3DS's 320 x 240"),
    'cross': dict(START=start(), FILES=ON, GUARDS="CROSSSELECT opened by its tab below, a Cross taken by its row, and given back by a tap on the empty picks", STEPS=[
        ('do', 'flags 227 235 1; wait 4'), *screen(),
        tap(TAB), tap(row(1)), ('do', 'wait 160'), tap(pick(0)), ('do', 'wait 60'),           # taken, given back
        tap(TAB), tap(row(1)), ('do', 'wait 160'), tap(slot(0)), ('expect', 'handpicks=1'), tap(OK),
        ('until', 'phase=fight', 900), ('until', 'form=SlashCross', 600)]),
    'select': dict(START=start(), FILES=ON, GUARDS="SELECT still hides the window, wherever it stands, and brings it back there", STEPS=[
        *screen(), ('do', 'press SELECT; wait 40'), ('expect', 'chipwindow=hidden'), ('do', 'press SELECT; wait 40'), ('expect', 'chipwindow=second')]),
    'capsules': soul(6, 0x800, 'chip 1 A 30; chip 154 * 14; ', [
        tap(slot(4)), ('expect', 'handpicks=1'), tap(slot(8)), ('do', 'wait 100'), ('expect', 'chipcursor=8'), tap(slot(8)), ('do', 'wait 40'),
        ('expect', 'handpicks=0'),                                # (taken, else the second tap had taken it: given back with its pick)
        tap(slot(4)), ('expect', 'handpicks=1'), tap(slot(9)), ('do', 'wait 100'), ('expect', 'chipcursor=9'), tap(slot(9)), ('do', 'wait 40'), ('expect', 'handpicks=0')]),
    'arm-change': soul(7, 0x3F, 'chip 1 A 30; chip 143 * 14; ', [
        tap(slot(0)), tap(slot(4)), ('expect', 'handpicks=2'), tap(slot(9)), ('do', 'wait 100'), ('expect', 'handpicks=1'),   # (the last pick into his button)
        tap(slot(8)), ('do', 'wait 40'), ('expect', 'handpicks=2')]),   # ... and out of it, by its other half
    'as-the-3ds-runs-it': dict(START=AS_3DS + start(DS), FILES=ON,
                               GUARDS="The window below costs the 3DS no second picture of the GBA's, no read of the game while drawing, and is drawn only as its cursor blinks", STEPS=[
        *screen(), ('expect', 'corepicture=covered'), AT_REST,
        ('do', 'press SELECT; wait 40'), ('expect', 'chipwindow=hidden'), ('expect', 'corepicture=covered'), ('do', 'press SELECT; wait 40'),
        tap(slot(1), DS), ('expect', 'handpicks=1'), AT_REST,
        tap(OK, DS), ('until', 'phase=fight', 900), ('do', 'wait 10'), ('expect', 'corepicture=drawn'), ('expect', 'drawwaits=0')]),
    'as-it-comes': dict(START=start(), GUARDS="With a second screen and nothing asked the window stays where BN6 has it, and a finger below takes nothing", STEPS=[
        *screen('main'), tap(slot(0)), tap(slot(1)), ('expect', 'handpicks=0'), ('expect', 'chipwindow=main'), ('expect', 'corepicture=drawn')]),
    'no-second-screen': dict(START=start(None), FILES=ON, GUARDS="The window asked below with no second screen there: on the main one, as BN6 has it", STEPS=screen('main')),
}
MANY['capsules']['GUARDS'] = "MeddySoul's two capsules, one place each: a tap takes either, a second gives it back with the pick it went to"
MANY['arm-change']['GUARDS'] = "ColonelSoul's button, two places as one: a tap on either half drops the last pick in, a second gives it back"
