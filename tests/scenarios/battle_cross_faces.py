"""A Falzar Cross's face in the emotion window. BN6 Gregar's table of faces
gives them its own five's, so SpoutCross showed HeatCross's window (a
player's report): each shows the face made of its own art (36 on, five to a
mood), Gregar's own five keep theirs (5 on)."""

# (a run's first layer, MegaMan free on it, no battle but the step's)
START = 'layer --seed 15 --net-biome 0 --dev god,quiet,hp=2000'

# (each Cross's flag and the face it shows)
FACES = {'HeatCross': (0xE2, 5), 'SpoutCross': (0xE7, 36), 'TomahawkCross': (0xE8, 37), 'TenguCross': (0xE9, 38), 'GroundCross': (0xEA, 39), 'DustCross': (0xEB, 40)}

# (BN6's ProtoMan at his third version)
TARGET = '13F@52'


def shown(cross):
    flag, face = FACES[cross]
    return dict(START=START, GUARDS=f"{cross}'s own face in the emotion window", STEPS=[
        ('do', f'flags {flag:#x} {flag:#x} 1; foes {TARGET}'),
        ('until', 'phase=custom', 900),
        ('do', 'wait 120; press UP; wait 40; press A; wait 100'),   # CROSSSELECT, his one Cross
        ('expect', f'emotionface={face}'),                          # ... on the Custom screen as it is chosen
        ('repeat', 'press A; wait 10', 'handpicks=1'),
        ('do', 'press START; wait 10; press A'),
        ('until', f'form={cross}', 1200),
        ('until', 'custom>=5', 900),
        ('expect', f'emotionface={face}'),
    ])


MANY = {cross.lower(): shown(cross) for cross in FACES}
