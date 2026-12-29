"""Collect in the NaviCust never drops NO DATA: BN4 viruses whose chips use
the wide reward form (ids past 511) drop their chip as Collect promises, and
battles whose foes have no chip in their reward rows (all-zenny SP viruses,
guardians whose Navi chips pay zenny) fall back to the normal reward instead
of 0xFFFF."""

EQUIP_COLLECT = [
    ('do', 'press START; wait 30; press DOWN; press DOWN; press DOWN; press A; wait 40; press A; wait 60'),
    ('expect', 'screen=navicust'),
    ('do', 'press A; wait 20; press RIGHT; wait 10; press DOWN; wait 10; press A; wait 20; press B; wait 20; press A; wait 40'),
    ('repeat', 'press A; wait 40', 'screen=status', 20),
    ('repeat', 'press B; wait 40', 'doing=map', 15),
    ('repeat', 'mash A 60; wait 20', 'chat=closed', 15),
]

START = 'layer --seed 15 --net-biome 0 --dev god,quiet,onehit,program=21'
GUARDIAN_START = 'layer --seed 3 --run-depth 3 --guardian 1 --dev god,quiet,onehit,program=21'


def win_foes(foes, expect_reward, moved_key):
    return EQUIP_COLLECT + [
        ('keep', 'chips zenny'),
        ('do', f'foes {foes}'),
        ('until', 'phase=custom', 900),
        ('do', 'press START; wait 10; press A'),
        ('until', 'phase=fight', 600),
        ('do', 'wait 40; wipe'),
        ('until', 'phase=results', 900),
        ('expect', expect_reward),
        ('repeat', 'press A; wait 40', 'doing=map', 20),
        ('expect', 'lastbattle=won'),
        ('moved', moved_key, 1) if moved_key == 'chips' else ('expect', 'zenny>0'),
    ]


MANY = {
    'wide-chip': dict(
        START=START,
        NEEDS=('bn4',),
        GUARDS='Collect recognizes wide chip rewards (ids >= 512) instead of returning NO DATA.',
        STEPS=win_foes('2D7@52', 'reward~chip ', 'chips'),
    ),
    'zenny-foe': dict(
        START=START,
        GUARDS='Collect falls back to a normal reward on all-zenny foes instead of returning NO DATA.',
        STEPS=win_foes('04@52', 'reward~zenny ', 'zenny'),
    ),
    'guardian': dict(
        START=GUARDIAN_START,
        GUARDS='Collect falls back to the guardian zenny reward instead of returning NO DATA.',
        STEPS=EQUIP_COLLECT + [
            ('keep', 'zenny'),
            ('do', 'by arena; wait 60'),
            ('repeat', 'press A; wait 40', 'chat=closed'),
            ('do', 'by arena; wait 5; hold AHEAD 90'),
            ('until', 'card=title', 600),
            ('until', 'chat=open', 600),
            ('repeat', 'press A; wait 30', 'phase=custom', 40),
            ('do', 'press START; wait 10; press A'),
            ('until', 'phase=fight', 600),
            ('do', 'wait 40; wipe'),
            ('until', 'phase=results', 900),
            ('expect', 'reward~zenny '),
            ('repeat', 'press A; wait 40', 'doing=map', 20),
            ('expect', 'zenny>0'),
        ],
    ),
}
