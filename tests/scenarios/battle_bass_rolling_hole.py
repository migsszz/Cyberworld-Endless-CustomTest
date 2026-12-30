"""BN5's Bass (3F5) launching Hell's Rolling across broken panels.

The wheel's floor check (BN5 0x080D476C) sets its own sub-phase byte (+0x09)
to 0x0C when the panel underneath has no floor (a hole), which the wheel's
dispatch (0x080D4608) indexes into its 4-entry jump table (0, 4, 8, 0x0C) to
end the wheel cleanly at 0x080D4729.

Previously tools/xnavirecipe.py walked inner routines with 'virus' context and
rewrote 0x080D477C's `movs r0, #0xC` to `#0xE` as if it were a Navi CurAction,
causing `ldr r1, [r1, #0xE]` to perform an unaligned word load and jump to a
rotated garbage address, hard-freezing the GBA as soon as a wheel reached a
hole. With the fix, the wheel ends cleanly and the battle stays responsive."""

START = 'layer --seed 15 --net-biome 0 --dev god,quiet,hp=2000,folder=167'
NEEDS = ('bn5',)

STEPS = [
    ('do', 'foes 3F5@52'),
    ('until', 'drawn~167', 900),
    ('do', 'wait 30; press A; wait 10; press A; wait 10; press START; wait 10; press A'),
    ('until', 'phase=fight', 900),
    # Wait until Bass begins Hell's Rolling at (6,2), then cast Geddon so every
    # empty panel becomes a hole right in front of the rolling wheel.
    ('do', 'wait 870; press A; wait 360'),
    ('expect', 'phase=fight'),
    # On the frozen GBA the Custom button never opens the Custom screen.
    ('do', 'press L'),
    ('until', 'phase=custom', 120),
]
