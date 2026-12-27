"""Slui's white screen after deleting Gregar on a 3DS. Leave RESULT
alone long enough to read it. The autopilot can dismiss both pages
even when the flash hides them."""


START = '--scene emu --seed 2 --dev onehit,quiet,hp=1350,god'
READ = [
    ('until', 'battlestep=won', 1200),
    ('do', 'wait 240'),
    ('expect', 'battlestep=won'),
    ('expect', 'fade=0%'),
    ('do', 'press A; wait 120'),
    ('expect', 'battlestep=won'),
    ('expect', 'fade=0%'),
    ('do', 'press A'),
]


def victory(depth, heat=False):
    return dict(
        START=f'{START} --run-depth {depth}' + (' --setup endless,0,0,0,1' if heat else ''),
        NEEDS=('bn5', 'bn4'),
        STEPS=[
            ('do', 'wait 150; mash A 360; wait 30; by arena; wait 45'),
            ('repeat', 'press A; wait 35', 'chat=closed'),
            ('do', ('press FAST; wait 8; ' if heat else '') + 'by arena; wait 10; hold AHEAD 72'),
            ('repeat', 'press A; wait 21', 'phase=custom', 64),
            ('expect', 'guardian~Gregar'),
            ('do', 'wait 65'),
        ] + ([
            ('do', 'press UP; wait 30; press A; wait 60; press START; wait 14; press A; wait 108'),
            ('until', 'form=HeatCross', 300),
            ('do', 'wipe'),
        ] if heat else [
            ('do', 'press START; wait 14; press A; wait 60'),
            ('repeat', 'mash B 36', 'enemyhp=0'),
        ]) + READ + [
            ('until', 'guardian~beaten', 300),
            ('expect', 'lastbattle=won'),
            ('repeat', 'press A; wait 30', 'data=fresh|data=waiting', 60),
        ])


MANY = {
    'gregar': victory(19, heat=True),
    'sp': victory(38),
    'lab': dict(START=START + ' --run-depth 19', STEPS=[
        ('do', 'wait 150; mash A 360; wait 30; lab 173@62/mm@22; wait 244'),
        ('expect', 'battlestep=custom'),
        ('do', 'press START; wait 14; press A; wait 108; wipe'),
    ] + READ + [('until', 'screen=map', 300)]),
}
