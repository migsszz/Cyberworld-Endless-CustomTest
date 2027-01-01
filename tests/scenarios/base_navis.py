"""The games' own Navis dive in MegaMan's place (docs/game/meta/custom-crosses.md, The games' own Navis)."""
NEEDS = ('bn5',)
HOME = ('repeat', 'mash A 60; wait 30', 'chat=closed')
FIGHT = ('repeat', 'press START; wait 10; press A; wait 60', 'phase=fight')
# (a foe of 80 HP held still a panel before him, his charged attack let go at it)
FROZEN = [('until', 'screen=map', 1200), ('do', 'wait 330'), HOME, ('do', 'foes 02@42'), ('until', 'phase=custom', 1200), FIGHT, ('do', 'wait 90; press RIGHT; status freeze 900; wait 50')]
CHARGE = ('do', 'hold B 190; wait 40; shot; wait 70')


def dives(navi, *steps):
    return dict(NEEDS=NEEDS, START=f'--scene emu --seed 6 --dev quiet,hp=900,character=-{navi}', STEPS=[*FROZEN, *steps])



def holds(navi, chip, *steps):
    """A hand of one `chip`, A held at a foe of 2000 HP two panels on"""
    return dict(
        NEEDS=NEEDS, START=f'layer --seed 15 --net-biome 0 --dev god,quiet,hp=2000,character=-{navi},folder={chip}',
        STEPS=[('do', 'foes 13F@52'), ('until', f'drawn~{chip}', 900), ('do', 'wait 60'), ('repeat', 'press A; wait 10', 'handpicks=1'), ('repeat', 'press START; wait 10; press A; wait 60', 'phase=fight'),
               ('until', 'custom>=20', 900), ('expect', 'hand=1'), ('do', 'status paralysis 900; wait 30; hold A 130; shot'), *steps])


MANY = {
    # (chosen on NAVI SELECT, whose first tab has the seventeen: who he is, what he does, no form to pick; remembered by the
    # next setup, which opens on him)
    'setup': dict(
        NEEDS=NEEDS, START='--scene setup --dev quiet',
        STEPS=[('do', 'wait 30'), ('expect', 'row=foot'), ('do', 'press DOWN; wait 10'), ('expect', 'row=navi'), ('do', 'press A; wait 20; shot'), ('expect', 'naviselect=MegaMan'), ('expect', 'naviplace=1/18'),
               ('do', 'press RIGHT; wait 20; press L; wait 20; shot'), ('expect', 'naviselect=HeatMan'), ('expect', 'navimoves=Buster 1x1+1, Flame 40x1+20'),
               ('do', 'press L; wait 10; press LEFT; wait 5; press LEFT; wait 30; shot'), ('expect', 'naviselect=ToadMan'), ('do', 'press A; wait 10'), ('expect', 'character=ToadMan'), ('expect', 'form=programs'),
               ('repeat', 'press START; wait 60', 'scene=emu'), ('until', 'screen=map|chat=open', 1200), ('expect', 'diver=ToadMan'), ('do', 'wait 60; shot'),
               ('restart', '--scene setup --dev quiet'), ('do', 'wait 40'), ('expect', 'naviselect=ToadMan')]),
    # (BN6's as BN6 has them played, each in his own attack; no Cross on them, none offered)
    'heatman': dives(33, ('expect', 'fightsas=1'), ('expect', 'enemyhp=80'), CHARGE, ('expect', 'enemyhp=40')),
    'elecman': dives(34, ('expect', 'fightsas=2'), CHARGE, ('expect', 'enemyhp=20')),
    'slashman': dives(35, ('expect', 'fightsas=3'), CHARGE, ('expect', 'enemyhp=20')),
    'eraseman': dives(36, ('expect', 'fightsas=4'), ('do', 'press LEFT; wait 20'), CHARGE, ('expect', 'enemyhp=10')),
    'chargeman': dives(37, ('expect', 'fightsas=5'), CHARGE, ('until', 'phase=results', 900)),
    'protoman': dives(1, ('expect', 'fightsas=11'), CHARGE, ('until', 'phase=results', 900)),
    # (BN5's each in the attacks he has there himself, no Soul's: docs/rom/bn5-navis-played.md)
    'gyroman': dives(2, ('expect', 'fightsas=0'), ('expect', 'fightsfive=2'), CHARGE, ('expect', 'enemyhp=60')),
    'gyroman-over-a-hole': dives(2, ('do', 'press UP; wait 20; hold B 2; wait 50'), ('expect', 'enemyhp=80'), ('do', 'status panel 3 1 1; wait 5; hold B 2; wait 4; shot; wait 40'), ('expect', 'enemyhp=79')),
    'searchman': dives(3, ('expect', 'fightsfive=3'), CHARGE, ('expect', 'enemyhp=30')),
    'napalmman': dives(4, ('expect', 'fightsfive=4'), ('do', 'hold B 40; shot; wait 30'), ('expect', 'enemyhp<=65'), ('expect', 'enemyhp>=50'), ('do', 'wait 40; press LEFT; wait 20'), ('expect', 'phase=fight')),
    'magnetman': dives(5, ('expect', 'fightsfive=5'), CHARGE, ('expect', 'enemyhp=40')),
    'meddy': dives(6, ('expect', 'fightsfive=6'), ('do', 'press LEFT; wait 20; press LEFT; wait 20'), CHARGE, ('until', 'phase=results', 900)),
    'colonel': dives(7, ('expect', 'fightsfive=7'), CHARGE, ('expect', 'enemyhp=30')),
    'shadowman': dives(8, ('expect', 'fightsfive=8'), CHARGE, ('expect', 'enemyhp=20')),
    'shadowman-decoy': dives(8, ('do', 'press LEFT; wait 20; press LEFT; wait 20; hold B 3; hold B+LEFT 10; wait 12; shot; wait 60'), ('expect', 'enemyhp=80')),
    'numberman': dives(9, ('expect', 'fightsfive=9'), ('do', 'press LEFT; wait 20; press LEFT; wait 20; hold B 190; wait 60; shot; wait 90; shot'), ('expect', 'enemyhp<80')),
    'tomahawkman': dives(10, ('expect', 'fightsfive=10'), ('do', 'hold B 190; wait 8; shot; wait 14; shot; wait 60'), ('expect', 'enemyhp=20')),
    'knightman': dives(11, ('expect', 'fightsfive=11'), CHARGE, ('until', 'phase=results', 900)),
    'toadman': dives(12, ('expect', 'fightsfive=12'), CHARGE, ('until', 'phase=results', 900)),
    # (the chips four of them charge: twice the damage; another's chip used as A is pressed)
    'napalmman-charges-fire': holds(4, 20, ('expect', 'hand=1'), ('do', 'wait 90; shot'), ('expect', 'hand=0'), ('expect', 'enemyhp<2000')),
    'toadman-charges-aqua': holds(12, 23, ('expect', 'hand=1'), ('do', 'wait 90; shot'), ('expect', 'hand=0'), ('expect', 'enemyhp=1800')),
    'searchman-charges-none': holds(3, 23, ('expect', 'hand=0'), ('do', 'wait 90'), ('expect', 'enemyhp=1900')),
    'magnetman-not-aqua': holds(5, 23, ('expect', 'hand=0'), ('do', 'wait 90'), ('expect', 'enemyhp=1900')),
    # (kept over the title and CONTINUE)
    'continue': dict(
        START='--scene emu --seed 6 --dev quiet,hp=900,character=-36',
        STEPS=[('until', 'screen=map', 1200), HOME, ('until', 'screen=map', 600), ('restart', '--scene title'), ('repeat', 'press START; wait 40', 'title=menu'), ('expect', 'cursor=continue'),
               ('repeat', 'press A; wait 40', 'scene=emu'), ('until', 'screen=map', 1200), ('expect', 'diver=EraseMan'), HOME, ('do', 'foes 02@42'), ('until', 'phase=custom', 1200), FIGHT, ('expect', 'fightsas=4')]),
    # (on a liberation's board with his own Cross held: he is the one in play, and no second of him beside him; his battle his own)
    'no-second-of-him': dict(
        START='--scene emu --seed 2 --run-depth 8 --dev dark,god,quiet,character=-33 --setup endless,0,0,0,1,0',
        STEPS=[('until', 'board=talk|board=move', 1200), ('repeat', 'press A; wait 20', 'board=move', 40), ('expect', 'diver=HeatMan'), ('do', 'press R; wait 30'), ('expect', 'inplay=MegaMan'), ('expect', 'board=move'),
               ('do', 'board dark; wait 5; press A; wait 20; press A'), ('until', 'phase=custom', 1200), FIGHT, ('expect', 'fightsas=1')]),
}
