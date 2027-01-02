"""A Navi who joins MegaMan on a layer (docs/game/buddies.md): he stands
beside MegaMan in the layer's battles with HP of his own, MegaMan's own
untouched by it; fallen, the battle goes on without him and he is back in
the next; he is in the guardian's battle too, and the battle won is the
run's as any."""

import battle_duel as duel
import battle_forms as forms
import custom_foes as foes
from custom_crosses import FOLDER

OWN = {'crosses.txt': f'folder {FOLDER}\nplay Lima\n'}
# (the Mods page's Buddy switch: one who comes along and is nothing else, a character or an encounter)
LONE = {'crosses.txt': f'folder {FOLDER}\nfoes\nbuddies\nbuddy Lima\n'}
NOVA = {'crosses.txt': f'folder {FOLDER}\nfoes\nbuddies\nbuddy Nova\n'}
OFF = {'crosses.txt': f'folder {FOLDER}\nplay Lima\nfoes\nbuddies\n'}
ARRIVE = [
    ('do', 'wait 150; mash A 300; wait 20'),
    ('repeat', 'mash A 60; wait 30', 'chat=closed'),
    ('until', 'screen=map', 600),
]


def start(extra, depth=2):
    return f'--scene emu --run-depth {depth} --seed 3 --dev quiet,{extra}'


def fight(foes):
    return [
        ('do', f'foes {foes}'),
        ('until', 'phase=custom', 1200),
        ('do', 'wait 60; press START; wait 6; press A'),
    ]


BESIDE = [('until', 'buddy~23 hp', 300), ('repeat', 'hold B 90; wait 10', 'phase=results', 30), ('expect', 'result=won')]

MANY = {
    # (ProtoMan's own shots: nobody else presses a button)
    'fights-by-himself': dict(NEEDS=('bn5',), START=start('buddy=1'), STEPS=ARRIVE + fight('25@52') + [
        ('until', 'buddy~01 hp 300', 300),
        ('until', 'enemyhp<130', 1500),
    ]),
    # (a Catack that rolls over his row: he falls, MegaMan fights on, and the next battle has him again)
    'falls-and-is-back': dict(NEEDS=('bn5',), START=start('buddy=12,hp=900', 3), STEPS=ARRIVE + fight('28@51') + [
        ('until', 'buddy~0C hp 0', 3000),
        ('do', 'wait 120'),
        ('expect', 'screen=battle'),
        ('expect', 'phase=fight'),
        ('do', 'wipe'),
        ('until', 'phase=results', 900),
        ('repeat', 'press A; wait 20', 'screen=map', 60),
    ] + fight('01@51') + [
        ('until', 'buddy~0C hp 300', 300),
    ]),
    # (MegaMan deleted is the run's end, whoever still stands beside him)
    'megaman-deleted': dict(START=start('buddy=33,hp=10', 3), STEPS=ARRIVE + fight('01@52') + [
        ('until', 'buddy~21 hp', 300),
        ('until', 'doing=gameover|scene=title', 3000),
        ('repeat', 'press A; wait 60', 'scene=title', 30),
        ('expect', 'ended=deleted'),
    ]),
    # (HeatMan is BN6's own: no other ROM)
    'bn6-alone': dict(START=start('buddy=33'), STEPS=ARRIVE + fight('25@52') + [
        ('until', 'buddy~21 hp', 300),
        ('until', 'enemyhp<130', 1500),
    ]),
    # (a guardian met as any, the two of them before him, and beaten as any)
    'guardian': dict(START='CYBERWORLD_AUTOPILOT=1 --scene emu --seed 3 --run-depth 3 --guardian 1 --dev onehit,quiet,buddy=35', STEPS=[
        ('until', 'battle=guardian', 6000),
        ('until', 'buddy~23 hp', 900),
        ('until', 'guardian=HeatMan beaten', 4000),
        ('until', 'data=fresh|data=waiting', 1500),
    ]),
    # (foes on both sides of them: he finds a panel, and they fight)
    'surrounded': dict(START=start('buddy=33,hp=1000,god'), STEPS=ARRIVE + fight('01@52 01@12 sides@33 mm@32') + [
        ('until', 'buddy~21 hp', 300),
        ('do', 'shot; wait 300; shot'),
        ('do', 'wipe'),
        ('until', 'phase=results', 900),
    ]),
    # (a duel is MegaMan's alone: battle_duel.py's own way in)
    'duel-alone': dict(START='--scene emu --seed 1 --run-depth 2 --dev onehit,quiet,buddy=33,duels=0 --talk duel:700', STEPS=duel.TAKE + duel.OK + [
        ('expect', 'battle=duel'),
        ('expect', 'buddy=none'),
    ]),
    # (MegaMan's form is his own: the buddy stays as he came)
    'beside-a-cross': dict(START='--scene emu --seed 1 --run-depth 2 --setup short,0,0,0,1 --dev god,quiet,buddy=35',
                           STEPS=[*forms.ARRIVE, ('do', 'press UP; wait 30; press A; wait 60'), *forms.FIGHT, ('expect', 'form=HeatCross'), *BESIDE]),
    'beside-a-beast': dict(START='--scene emu --seed 1 --run-depth 2 --dev god,powers,quiet,buddy=35',
                           STEPS=[*forms.ARRIVE, ('do', 'press START; wait 10; press DOWN; wait 10; press A; wait 60'), *forms.FIGHT, ('expect', 'form=BeastOut'), *BESIDE]),
    # (a character of the player's own beside him: his shield, his combo and his chips, his HP where BN6 writes an enemy's)
    'own-whole-kit': dict(START=start('buddy=101,hp=900', 6), FILES=OWN, STEPS=ARRIVE + fight('28@51') + [
        ('until', 'buddy~own hp 300', 300), ('expect', 'buddykit~tier 0 shield 1 special 0 combo 1 held 3 '), ('do', 'wait 30; shot'),
        ('until', 'buddykit~moves 2|buddykit~moves 3', 1500), ('until', 'enemyhp<200|phase=results', 1500)]),
    # (... who says who he is as he joins)
    'own-alone': dict(START=start('buddy=101,hp=900', 6), FILES=LONE, STEPS=ARRIVE + fight('28@51') + [('until', 'buddy~own hp', 600)]),
    'encounter': dict(START=start('buddy=101,hp=900,god', 6), FILES=NOVA, STEPS=ARRIVE + fight('25@52') + [
        ('until', 'buddy~own hp', 600), ('until', 'enemyhp<130', 3000), ('do', 'shot')]),
    'own-off': dict(START=start('buddy=101,hp=900', 6), FILES=OFF, STEPS=ARRIVE + fight('28@51') + [('do', 'wait 200'), ('expect', 'buddy=none')]),
    'own-says': dict(START='--scene emu --run-depth 2 --seed 3 --dev buddy=101', FILES=OWN, STEPS=[('until', 'talk=director', 1500), ('do', 'mash A 400; wait 90; shot')]),
    # (... and out of the guardian's room for one of them who fights in his place, back after it)
    'own-and-a-foe': dict(START='--scene emu --seed 6 --run-depth 6 --dev quiet,hp=900,ownfoe=1,buddy=101', FILES=OWN, STEPS=foes.ARENA + [
        foes.FIGHT, ('expect', 'rivalnavi~Lima hp '), ('expect', 'buddy=none')]),
}
