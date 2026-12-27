"""Agergo100's ice report. On a Surrounded field the two red columns
are the whole width of the player's side. A horizontal step onto ice
ends at the edge whichever way MegaMan faces. A third icy row still
carries him vertically."""
START = 'layer --seed 15 --net-biome 0 --dev god,quiet,hp=2000'


def slide(left, turned, field):
    start, end = (4, 3) if left else (3, 4)
    steps = [
        ('do', f'foes 06@63 sides@33 mm@{start}2 field@{field}'),
        ('until', 'turn>=1', 900),
        ('do', 'wait 90; press START; wait 15; press A'),
        ('until', 'phase=fight', 600),
        ('do', 'status paralysis 900; wait 30'), ('until', 'custom>=20', 300),
        ('expect', f'megaman=stands column {start} row 2'),
    ]
    if turned:
        steps.append(('repeat', 'hold R 5; wait 30', 'megamanfaces=left', 6))
    steps += [
        ('do', 'press ' + ('LEFT' if left else 'RIGHT') + '; wait 60'),
        ('expect', 'megamanfaces=' + ('left' if turned else 'right')),
        ('expect', 'megamanpanel=' + ('plain' if field == '00' else 'ice')),
        ('expect', f'megaman=stands column {end} row 2'),
    ]
    if field == 'BE':
        steps += [('do', 'press UP; wait 30; press DOWN; wait 45'),
                  ('expect', f'megaman=stands column {end} row 3')]
    return dict(START=START, STEPS=steps)


MANY = {
    'turned-right-step': slide(False, True, '41'),
    'turned-left-step': slide(True, True, 'BE'),
    'unturned': slide(False, False, 'BE'),
    'turned-plain': slide(False, True, '00'),
}
