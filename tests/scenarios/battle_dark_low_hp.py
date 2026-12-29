"""BN5's own DarkChips, which wait until MegaMan is worried, at a quarter
of his HP or less (docs/game/meta/darkchips.md, When he worries). HUB3180's
report, 28 December 2026: DarkWide in the folder "never showed up like
other dark chips". A battle opened as worried as his HP said, but the first
hand can't hold the chip, and one Cannon landed on the first screen calmed
him before the second: whoever hit what he aimed at never saw it. While
his HP stays that low it comes now, whatever he lands. Above a quarter it
waits as before."""

DARKWIDE = '216T'
# (a folder of Cannon A with DarkWide its last; a CanGard two panels before MegaMan, so the Cannon reaches it, or a row above)
AHEAD, ABOVE = '205@52', '205@51'


def battle(guards, hp, foe, steps, comes=True):
    """The first hand, which never holds DarkWide, then the fight as `steps` play it, then the second hand: DarkWide in it or not."""
    return dict(
        GUARDS=guards, NEEDS=('bn5',),
        START=f'layer --seed 15 --net-biome 0 --dev quiet,hp=2000/{hp}',
        STEPS=[
            ('do', f'chip 1 A 29; chip 216 T 1; foes {foe} mm@22'),
            ('until', 'turn>=1', 1200),
            ('expect', f'drawn!~{DARKWIDE}'),
            ('do', 'wait 90; press A; wait 20; press START; wait 10; press A'),
            ('repeat', 'wait 4', 'custom>=1', 90),             # (as the fight begins, before the CanGard's first shot)
            *steps,
            ('until', 'custom>=100', 2400),
            ('do', 'press L; wait 150; shot'),
            ('until', 'turn>=2', 600),
            ('expect', f'drawn{"~" if comes else "!~"}{DARKWIDE}'),
        ])


def cannon(hp, left):
    """The Cannon used at the foe, which has `left` HP after it. MegaMan leaves its row, since a hit wakes it."""
    return [('do', 'status paralysis 6000; wait 20; press A; wait 40; press UP; wait 90'),
            ('expect', f'enemyhp={left}'), ('expect', f'hp={hp}/2000')]


MANY = {
    'hit': battle("At a quarter of his HP DarkWide is in the second hand, though the first hand's Cannon landed.", 500, AHEAD, cannon(500, 240)),
    'miss': battle("At a quarter of his HP DarkWide is in the second hand where the Cannon missed.", 500, ABOVE, cannon(500, 280)),
    'fell': battle("Hit down to under a quarter of his HP in the fight, MegaMan finds DarkWide in the second hand.", 600, AHEAD,
                   [('until', 'hp=400/2000', 900), ('do', 'press UP; status paralysis 6000')]),
    'above': battle("Over a quarter of his HP, his mood calm, DarkWide waits.", 520, ABOVE, cannon(520, 280), comes=False),
}
