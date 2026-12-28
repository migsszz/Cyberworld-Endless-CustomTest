"""MegaMan's HP as the second screen's strip shows it, on the map, over the PET's pages and through a battle: never another
number for a moment. It was read from the battle's fighters wherever he was off the map. Green Area's map keeps something else
in that memory, which read 0/0 from the PET's menu on and as a battle began, and as any battle closed its fighters were gone and
the HP he had walked in with stood there again."""
START = '--scene emu --run-depth 2 --seed 3 --net-biome 3 --dev quiet'
NEEDS = ('bn5', 'bn4')
ARRIVE = [
    ('do', 'wait 150; mash A 300; wait 20'),                    # the arrival's words paged
    ('repeat', 'mash A 60; wait 30', 'chat=closed'),
    ('until', 'screen=map', 600),
    ('expect', 'hp=100/100'),
]


def each_frame(n, *says):
    """`says` held by each of the next n frames"""
    return [step for _ in range(n) for step in (('do', 'wait 1'), *(('expect', s) for s in says))]


MANY = {
    'the-pet-in-green-area': dict(START=START, NEEDS=NEEDS, STEPS=[
        *ARRIVE,
        ('repeat', 'press START; wait 40', 'screen=pet', 6),
        ('expect', 'hp=100/100'),
        ('do', 'press RIGHT; wait 8; press DOWN; wait 8; press A'),
        ('until', 'screen=mail', 300),
        ('do', 'wait 30'),
        ('expect', 'hp=100/100'),
    ]),
    'a-battle-there': dict(START=START, NEEDS=NEEDS, STEPS=[
        *ARRIVE,
        ('do', 'foes 01@52'),
        *each_frame(30, 'hp=100/100'),                          # BN6 clears the map's things in its first frame (the 18th)
        ('expect', 'doing=battle'),
        ('until', 'phase=custom', 600),
        ('do', 'wait 60; press START; wait 10; press A'),
        ('until', 'phase=fight', 600),
        ('repeat', 'wait 10', 'hp=90/100', 120),                # a Mettaur's wave, MegaMan standing
        ('do', 'wipe'),
        ('until', 'phase=results', 900),
        ('do', 'wait 150'),
        ('repeat', 'press A; wait 2', 'phase=other', 60),       # the results shut: some 16 frames of the battle left
        *each_frame(6, 'doing=battle', 'hp=90/100'),
        ('until', 'screen=map', 300),
        ('expect', 'hp=90/100'),
    ]),
}
