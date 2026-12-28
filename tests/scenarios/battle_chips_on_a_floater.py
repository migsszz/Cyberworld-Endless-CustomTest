"""An older net's spread shot on a Navi that floats (HUB3180's report, 27
December 2026: DrkVulcn did nothing to Bass). BN6 hides a floating object
from every shot without its own mark, and gives its own Spreader's and
Vulcan's that mark as they fly; BN4's and BN5's copies of the shot flew
through him and never burst. Each chip is used on Bass, held on
MegaMan's row, and takes from him what it takes from anybody."""

# (a run's first layer, MegaMan free on it, no battle but the step's; a hand of one chip)
START = 'layer --seed 15 --net-biome 0 --dev god,quiet,hp=2000,folder={}'

# (BN6's Bass in his first form, on MegaMan's row)
BASS, HP = '16D@52', 1800


def on_bass(chip, needs, left):
    """`chip` picked and used on Bass, his HP down to `left` and no further."""
    return dict(START=START.format(chip), NEEDS=needs, STEPS=[
        ('do', f'foes {BASS}'),
        ('until', f'drawn~{chip}', 900),
        ('do', 'wait 60'),
        ('repeat', 'press A; wait 10', 'handpicks=1'),
        ('do', 'press START; wait 10; press A'),
        ('until', 'phase=fight', 900),
        ('do', 'status paralysis 1500; wait 60'),
        ('expect', 'enemypanels=52'),
        ('expect', f'nextchip={chip}'),
        ('expect', f'enemyhp={HP}'),
        ('do', 'press A'),
        ('until', f'enemyhp={left}', 900),
        ('do', 'wait 120'),
        ('expect', f'enemyhp={left}'),
    ])


MANY = {
    'vulcan1': on_bass(5, (), HP - 3 * 10),               # BN6's own, which always struck him
    'drkvulcn': on_bass(601, ('bn5', 'bn4'), HP - 24 * 20),
    'drkspred': on_bass(594, ('bn5', 'bn4'), HP - 400),
    'heatshot': on_bass(588, ('bn5', 'bn4'), HP - 40),
    'bubbler': on_bass(591, ('bn5', 'bn4'), HP - 50),
}
