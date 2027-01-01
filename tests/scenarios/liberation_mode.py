"""The Liberation mode (docs/game/liberation/mode.md): a run that starts in
Lan's HP, its base between two missions. Its pull gives an ally first and
three for nothing, its shops and requests are there, the PET's TEAM trades
an ally with one on the bench, in the base and on a board, and CONTINUE
keeps all of it. Seed 3's first three pulls are two allies and a chip."""
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from custom_crosses import PLAYS  # noqa: E402
from liberation_board import PRIZED, Course, cleared  # noqa: E402

START = '--scene home --setup liberation --seed 3 --dev quiet,zenny=90000'
FREE = ('until', 'held=none', 600)
HOME = [('until', 'chat=open', 900), ('repeat', 'mash B 60', 'chat=closed', 20), FREE]
ONE = [('do', 'press A; wait 30; press A; wait 30')]      # a pull, its turn cut short
TO_PULL = HOME + [('do', 'place 16 -180 0; wait 20; press A; wait 10'), ('repeat', 'press A; wait 20', 'screen=pull', 20), ('do', 'wait 10')]
# (thirteen pulls: more allies than the team has places)
MANY_PULLS = TO_PULL + (ONE + [('do', 'press A; wait 20')]) * 13 + [('do', 'press B; wait 20'), FREE]
TO_TEAM = [('do', 'press START; wait 60; press RIGHT; press A; wait 30'), ('until', 'screen=team', 120)]
# (the first place's Navi traded with the bench's first)
TRADE = [('do', 'press A; wait 5; press DOWN; press DOWN; press DOWN; press DOWN; press A; wait 5')]
TO_BOARD = [('do', 'place 304 -16 0; wait 30'), ('repeat', 'press B; wait 30', 'board=move', 90), ('do', 'mash B 60; wait 30')]
# The game quit as a player quits it, then CONTINUE from the title
CONTINUED = [('restart', '--scene title'), ('repeat', 'press START; wait 40', 'title=menu'), ('expect', 'cursor=continue'),
             ('repeat', 'press A; wait 40', 'scene=emu')]

MANY = {
    'pull': dict(
        GUARDS="The first pull is an ally for nothing, the next two are free as well, and the fourth is paid in zenny.",
        START=START,
        STEPS=TO_PULL + [
            ('expect', 'pull~free 3'), ('expect', 'liballies=0'), ('keep', 'zenny'),
        ] + ONE + [('expect', 'pulled~ally'), ('expect', 'liballies=1'), ('moved', 'zenny', 0), ('do', 'press A; wait 20'), ('expect', 'pull~free 2')] +
        ONE + [('do', 'press A; wait 20')] + ONE + [('do', 'press A; wait 20'), ('expect', 'pull~free 0'), ('moved', 'zenny', 0)] +
        ONE + [('expect', 'zenny<90000'), ('expect', 'libpulls=4')]),
    'team': dict(
        GUARDS="TEAM in the PET trades the first ally for the first on the bench, in the base and again on the board, and CONTINUE keeps the board's team.",
        START=START,
        NEEDS=('bn5',),
        STEPS=MANY_PULLS + [('expect', 'liballies>4'), ('expect', 'libteamset~KnightMan,ChargeMan')] + TO_TEAM + TRADE + [
            ('expect', 'libteam~Meddy,ChargeMan'), ('do', 'press B; wait 20; press B; wait 60'), ('expect', 'libteamset~Meddy,ChargeMan'),
        ] + TO_BOARD + [('expect', 'mate1~Meddy 300/300 ready'), ('expect', 'mate4~ready')] + TO_TEAM + TRADE + [
            ('do', 'press B; wait 20; press B; wait 120'), ('repeat', 'press B; wait 20', 'board=move', 40),
            ('expect', 'mate1~KnightMan 400/400 ready'), ('keep', 'libteamset liballies libpulls boardphase'),
        ] + CONTINUED + [('repeat', 'press B; wait 20', 'board=move', 120), ('same', 'libteamset liballies libpulls boardphase'),
                         ('expect', 'mate1~KnightMan 400/400 ready')]),
    'counters': dict(
        GUARDS="Both of the base's shops open on a stock, and its Request BBS asks what a mission can answer.",
        START=START,
        STEPS=HOME + [
            ('do', 'place 120 -185 0; wait 20; press A; wait 20'), ('repeat', 'press A; wait 30', 'screen=shop', 12), ('do', 'wait 90'),
            ('expect', 'shoprows>3'), ('repeat', 'press B; wait 60', 'screen=town', 12), ('repeat', 'press B; wait 30', 'chat=closed', 12), FREE,
            ('do', 'place 168 -185 0; wait 20; press A; wait 20'), ('repeat', 'press A; wait 30', 'screen=shop', 12), ('do', 'wait 90'),
            ('expect', 'shoprows>1'), ('repeat', 'press B; wait 60', 'screen=town', 12), ('repeat', 'press B; wait 30', 'chat=closed', 12), FREE,
            ('do', 'place -112 -98 7; wait 10; press A; wait 30'), ('repeat', 'press A; wait 40', 'screen=requests', 12),
        ]),
}

# (seed 5's second mission, MegaMan alone on it with BN6's ROM: the board of liberation_board.py's cleared/under-par)
MANY['mission'] = dict(
    GUARDS="A mission won leads back to Lan's HP, heals MegaMan (he came back as hurt as he left: a player's report), pays its zenny, BugFrags and HPMemory, MegaMan says so, and the next mission waits.",
    START='--scene emu --setup liberation --seed 5 --run-depth 5 --dev quiet',
    STEPS=cleared(PRIZED, ('expect', 'boardexit=open'), ('do', 'hurt; wait 2'), ('expect', 'hp=50/100'), ('keep', 'zenny bugfrags'), ('expect', 'libmission=2'),
                  ('do', 'hold DOWN+RIGHT 60'), ('until', "place=Lan's HP", 1500), ('until', 'chat=open', 900),
                  ('expect', 'libmission=3'), ('moved', 'zenny', 1500), ('moved', 'bugfrags', 8), 
                  ('repeat', 'press B; wait 30', 'chat=closed', 20), ('until', 'hp=200/200', 300)))


def trade(down):
    """The place `down` rows under the team's first chosen in TEAM, then the bench's first."""
    return [('do', 'press DOWN; ' * down + 'press A; wait 5; ' + 'press DOWN; ' * (4 - down) + 'press A; wait 5')]


# (MegaMan's word on a program not on the board yet paged first)
AGAIN = [('do', 'mash B 200; wait 30'), ('repeat', 'press START; wait 60', 'screen=pet|chat=open', 4), ('repeat', 'press B; wait 30', 'chat=closed', 12),
         ('repeat', 'press START; wait 60', 'screen=pet', 4)] + [('do', 'press RIGHT; press A; wait 30'), ('until', 'screen=team', 120)]
SHUT = [('do', 'press B; wait 20; press B; wait 20; press B; wait 100'), ('repeat', 'press B; wait 20', 'board=move', 40)]
fight = Course()
fight.steps = []
fight.command('dark').take().win(1).paged()
MANY['moved'] = dict(
    GUARDS="A Navi benched after his move has had it: he cannot take the place of the Navi in play that phase, and in "
           "another's he has acted (he was fresh there, and fought twice in a phase).",
    START=START + ',god',
    NEEDS=('bn5',),
    STEPS=MANY_PULLS + TO_BOARD + [
        ('do', 'press R; wait 30'), ('repeat', 'press B; wait 20', 'board=move', 40), ('expect', 'inplay=KnightMan'),
    ] + fight.steps + [('repeat', 'press R; wait 60', 'inplay=ChargeMan', 6), ('expect', 'mate1~acted')] + TO_TEAM + TRADE + SHUT + [
        ('expect', 'mate1~Meddy 300/300 acted'), ('expect', 'inplay=ChargeMan'), ('keep', 'libteamset'),
    ] + AGAIN + trade(1) + SHUT + [('same', 'libteamset'), ('expect', 'mate2~ChargeMan 300/300 inplay')] + AGAIN + trade(2) + SHUT + [
        ('expect', 'mate3~KnightMan'), ('expect', 'mate3~acted')])

# (seed 8's first ally is Foxtrot, whose charged attack rolls: ScrenDiv)
mine = Course()
mine.steps = []
mine.command('dark').take().add(('expect', 'inplay=Foxtrot'), ('expect', 'matebody=own'), ('expect', 'hp=300/300')).win(1).paged()
ON_BOARD = ('repeat', 'press B; wait 20', 'board=move', 120)
MANY['own-character'] = dict(
    GUARDS="A character of the player's own is an ally like the others: pulled, on the team, his battle fought as himself on "
           "an ally's HP, MegaMan himself again after it, and CONTINUE has him on the board again.",
    START=START.replace('--seed 3', '--seed 8') + ',god',
    FILES=PLAYS,
    NEEDS=('bn5',),
    STEPS=TO_PULL + ONE + [('expect', 'pulled~ally'), ('do', 'press A; wait 20; press B; wait 20'), ('expect', 'libteamset~Foxtrot')] +
        TO_BOARD + [('do', 'press R; wait 30'), ON_BOARD, ('expect', 'inplay=Foxtrot')] + mine.steps + [
            ('expect', 'matebody=none'), ('expect', 'mate1~Foxtrot 300/300 acted'), ('keep', 'libteamset')] +
        CONTINUED + [ON_BOARD, ('same', 'libteamset'), ('expect', 'mate1~Foxtrot 300/300')])
