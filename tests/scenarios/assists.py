"""Options' Accessibility page (docs/game/accessibility.md, src/core/assist.h):
what each of its lines does to a run, beside the same run as the game was
designed, where the difference is one a state line shows. Every line as it
comes and after a restart: tests/scenarios/screens_options.py."""
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import scenarios_online as online  # noqa: E402
from layer_keepers import ARRIVE, BUY, leave  # noqa: E402
from online_week import dive  # noqa: E402

# (settings: the data folder's settings.ini read, as a player's start does; 01 Mettaur, 02 Mettaur2 of 80 HP, in MegaMan's row)
NET = '--scene emu --seed 1 --run-depth {depth} --dev settings,quiet{dev}'
# (act 2's layer 5: its Net Dealer has the half energy. A's reach wide, as `by shop` puts MegaMan down for)
DEALER = 'CYBERWORLD_STATE_POS=1 --scene emu --seed 7 --run-depth 5 --dev settings,quiet,hp=1501/400,zenny=6000'
COUNTER = ARRIVE + [('until', 'frame>=650', 700), ('do', 'by shop; wait 10'), ('repeat', 'press A; wait 30', 'screen=shop'), ('do', 'wait 105')]
# (no quiet: BN6's own random battles come)
WILD = '--scene emu --seed 1 --run-depth 2 --dev settings'
ABOUT = 'hold UP+LEFT 40; hold DOWN+RIGHT 40'
HALF = ('do', 'press DOWN; wait 14; ' * 5 + 'wait 1')            # (past his four chips and the small energy)
READY = ('repeat', 'press A; wait 40', 'held=none', 30)
OPEN = ('repeat', 'press START; wait 10; press A; wait 60', 'phase=fight')
WON = [('until', 'phase=results', 900), ('repeat', 'press A; wait 40', 'screen=map', 20)]
# (a Cannon in the first hand's place, chosen and used)
CANNONS = ('do', 'chip 1 A 29')
JUSTICE = ('do', 'chip 140 J 29')
CHOSEN = ('repeat', 'press A; wait 20; press START; wait 10; press A; wait 60', 'phase=fight')
AIM = [('until', 'hand=1', 600), ('do', 'status paralysis 3000')]
SHOOT = AIM + [('repeat', 'press A; wait 40', 'hand=0', 6)]


def run(settings, steps, guards, dev='', depth=2, start=NET):
    return dict(GUARDS=guards, START=start.format(depth=depth, dev=dev), FILES={'settings.ini': settings}, STEPS=steps)


def fight(foes, *before):
    return [('do', 'wait 300'), READY, *before, ('do', f'foes {foes}'), ('until', 'phase=custom', 1200)]


def hit(settings, hp, guards):
    """The first wave of a Mettaur in MegaMan's row, 10 HP of BN6's."""
    return run(settings, [*fight('01@52'), OPEN, ('until', 'hp!=100/100', 1500), ('expect', f'hp={hp}/100')], guards)


def slower(percent, frames, start=NET):
    """A fight's frames in 300 of the loop's, and the Custom screen's in 60."""
    return run(f'battle_speed = {percent}\n', [
        *fight('01@52'), ('do', 'wait 30'), ('keep', 'gameframe'), ('do', 'wait 60'), ('moved', 'gameframe', 60),
        OPEN, ('keep', 'gameframe'), ('do', 'wait 300'), ('expect', 'phase=fight'), ('moved', 'gameframe', frames),
    ], f'Battle speed {percent}%: {frames} frames of a fight in 300 of the loop, the Custom screen at its own pace.', dev=',god', start=start)


def access(line):
    """The PET's Options, its Accessibility page, the cursor on this line."""
    return [('repeat', 'press START; wait 40', 'screen=pet', 6), ('do', 'press UP; wait 10; press UP; wait 10; press A; wait 60'),
            ('repeat', 'press R; wait 20', 'screen=options-access', 4), ('repeat', 'press DOWN; wait 6', f'line={line}', 12)]


# (... and back to the map)
CLOSED = [('repeat', 'press B; wait 45', 'screen!~options', 3), ('repeat', 'press B; wait 45', 'screen!~pet', 6)]


def page(rests):
    """The Accessibility page says whether the lines rest here."""
    return [*access('damage_taken'), ('expect', 'value=None'), ('expect', f'rests={rests}'), *CLOSED]


# (every line that changes play, as far from the game as designed as it goes)
ALL = 'damage_taken = 0\ndamage_dealt = 300\nhp_after_battle = full\nafter_defeat = last_save\nhealing_prices = flat\nrandom_battles = none\nbattle_speed = 60\n'
ONLINE = dict(START=online.HOME + ',settings', NEEDS=online.NEEDS, SERVER=True, FILES={'settings.ini': ALL})
# (TwinLdrs, a Program Advance: twelve white pictures in a hundred frames)
TWINS = ('do', 'chip 348 * 29')
# (the fist's shake: 41 frames, some pixels each)
QUAKE = [*fight('02@52', JUSTICE), CHOSEN, *AIM, ('do', 'press A; wait 10'), ('expect', 'camerashake>=20')]
MANY = {
    'hit-as-designed': hit('', 90, "A Mettaur's wave takes 10 HP with every line as it came."),
    'hit-half': hit('damage_taken = 50\n', 95, 'Damage taken 50%: the same wave takes 5.'),
    'hit-none': run('damage_taken = 0\n', [
        *fight('01@52 01@41 01@63'), OPEN, ('do', 'wait 900'), ('expect', 'phase=fight'), ('expect', 'hp=100/100'),
    ], 'Damage taken None: three Mettaurs take no HP in fifteen seconds.'),
    'dealt-as-designed': run('', [*fight('02@52', CANNONS), CHOSEN, *SHOOT, ('until', 'enemyhp!=80', 120), ('expect', 'enemyhp=40')],
                             'A Cannon leaves a Mettaur2 half its 80 HP with every line as it came.'),
    'dealt-double': run('damage_dealt = 200\n', [*fight('02@52', CANNONS), CHOSEN, *SHOOT, ('until', 'down=1', 120)],
                        'Damage dealt 200%: the same Cannon deletes it.'),
    'hp-full': run('hp_after_battle = full\n', [
        *fight('01@52'), OPEN, ('until', 'hp!=100/100', 1500), ('repeat', 'mash B 30', 'down>=1', 60), *WON, ('expect', 'hp=100/100'),
    ], 'HP after battle Full: a battle that cost HP leaves MegaMan whole on the map.', dev=',onehit'),
    'last-save': run('after_defeat = last_save\n', [
        ('do', 'wait 300'), READY, ('keep', 'layer zenny'), ('expect', 'hp=40/100'),
        *fight('01@52 01@41 01@63'), OPEN, ('until', 'doing=gameover', 3000), ('until', 'screen=map', 3000), ('until', 'held=none', 900),
        ('same', 'layer zenny'), ('expect', 'hp=100/100'), ('expect', 'clip=none'),
        *fight('01@52 01@41 01@63'), OPEN, ('until', 'doing=gameover', 3000), ('until', 'screen=map', 3000), ('until', 'held=none', 900),
        ('restart', '--scene title --dev settings'), ('repeat', 'press START; wait 40', 'title=menu'), ('expect', 'cursor=continue'),
        ('repeat', 'press A; wait 40', 'scene=emu'), ('until', 'screen=map', 1200), ('same', 'layer zenny'),
    ], 'After a defeat Last save: a deletion leads back onto the layer at full HP, again and again, and the run is still there to go on with.',
        dev=',fragile,hp=100/40'),
    'prices-flat': run('reach = wide\nhealing_prices = flat\n', [
        *COUNTER, HALF, ('expect', 'price=500'), ('expect', 'stock=1'), ('keep', 'price zenny'),
        ('do', BUY), ('expect', 'halfenrg=1'), *leave(), ('moved', 'zenny', '-price'),
    ], "Healing prices Flat: act 2's half energy costs the first act's 500 zenny, not 600.", start=DEALER),
    'prices-turned-at-the-counter': run('reach = wide\n', [
        *COUNTER, HALF, ('expect', 'price=600'),
        ('do', 'press OPTIONS; wait 40'), ('repeat', 'press R; wait 20', 'screen=options-access', 4),
        ('repeat', 'press DOWN; wait 6', 'line=healing_prices', 12), ('do', 'press RIGHT; wait 6'), ('expect', 'value=Flat'),
        ('do', 'press B; wait 30'), ('expect', 'screen=shop'), ('expect', 'price=500'), ('expect', 'stock=1'), ('keep', 'price zenny'),
        ('do', BUY), ('expect', 'halfenrg=1'), *leave(), ('moved', 'zenny', '-price'),
    ], 'Turned with the Net Dealer\'s list open, the price there turns at once, and is what he takes.', start=DEALER),
    'found-as-designed': run('', [('do', 'wait 300'), READY, ('repeat', ABOUT, 'screen=battle', 7)],
                             'Viruses find MegaMan who runs up and down with every line as it came.', start=WILD),
    'found-half': run('random_battles = half\n', [
        ('do', 'wait 300'), READY, ('do', '; '.join([ABOUT] * 7)), ('expect', 'screen=map'), ('expect', 'battles=0'),
        ('repeat', ABOUT, 'screen=battle', 8),
    ], 'Random battles Half: the first that comes on the same way is left out, the second is not.', start=WILD),
    'found-never': run('random_battles = none\n', [
        ('do', 'wait 300'), READY, ('do', '; '.join([ABOUT] * 40)), ('expect', 'screen=map'), ('expect', 'battles=0'),
        ('do', 'battle'), ('until', 'screen=battle', 600),
    ], 'Random battles None: nothing finds him on the same way, and a battle forced on him still starts.', start=WILD),
    'exit-never': run('random_battles = none\n', [
        ('do', 'wait 300'), READY, ('expect', 'exitpad=open'), ('do', 'by exit; wait 2'), ('until', 'layer=3', 1200),
    ], 'Random battles None: a layer owes no battle, so its exit leads down unfought.', start=WILD),
    'exit-turned': run('', [
        ('do', 'wait 300'), READY, ('expect', 'exitpad=shut'), *access('random_battles'), ('do', 'press RIGHT; wait 6; press RIGHT; wait 6'),
        ('expect', 'value=None'), *CLOSED, ('until', 'exitpad=open', 60),
    ], 'Random battles turned to None on a layer: its shut exit opens.', start=WILD),
    'slower-60': slower(60, 180),
    'slower-90': slower(90, 270),
    # (the core on a thread of its own, as on the New 3DS and the Vita: another way through the loop)
    'slower-thread': slower(60, 180, 'CYBERWORLD_EMU_THREAD=1 ' + NET),
    'flashes-soft': run('flashes = soft\n', [
        *fight('02@52 02@61 02@63', TWINS), CHOSEN, ('expect', 'dimmed=0'), *AIM, ('do', 'press A'), ('until', 'dimmed>=100', 400),
    ], "Flashes Soft: TwinLdrs' white pictures come in under black.", dev=',god'),
    'shakes-as-designed': run('', [*QUAKE, ('expect', 'cameraoff!=0 0')], "JustcOne's fist shakes the camera with every line as it came.", dev=',god'),
    'shakes-never': run('shaking = off\n', QUAKE + [('expect', 'cameraoff=0 0'), ('do', 'wait 1')] * 20,
                        'Shaking Off: the same fist leaves the camera where it is, frame by frame.', dev=',god'),
    'rests-online': dict(ONLINE, GUARDS="The lines that change play rest in the Net Square and in the week's net, and their page says so. Home again from the Square they count.", STEPS=online.course(
        online.paged(), page('no'), online.into_square(), page('yes'), online.home_again(), page('no'),
        ('do', 'place -40 -8 7; wait 20; place 16 72 3; wait 10'), online.soon('visit=square', '', 900), online.soon('held=none', '', 600), dive(), page('yes'))),
    # (an online game plays on between two steps: at least the frames waited, where a slowed fight has 36 of them)
    'hit-in-the-weeks-net': dict(ONLINE, GUARDS="With every line that changes play turned, a Mettaur's wave takes its 10 HP in the week's net, at BN6's pace.", STEPS=online.course(
        online.into_square(), dive(), ('expect', 'hp=100/100'), ('do', 'foes 01@52'), ('until', 'phase=custom', 1200), OPEN,
        ('keep', 'gameframe'), ('do', 'wait 60'), ('moved', 'gameframe', '>=60'), ('until', 'hp!=100/100', 1500), ('expect', 'hp=90/100'))),
}
