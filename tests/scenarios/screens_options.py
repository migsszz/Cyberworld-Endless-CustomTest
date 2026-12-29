"""Options (src/core/options.c): each line of its Display, Audio,
Accessibility and Game pages turned, shown changed, and still so after the game was quit and
started again (settings.ini); START's question putting a page back as it
came, No keeping it; the page and the lines it was left on kept; and the
same Options from the PET in a run, a setting made on either side holding
on the other."""

# (settings: a headless start reads the data folder's settings.ini, as a player's start does)
TITLE = '--scene title --dev settings'
TWO = TITLE + ' --second-size 413x360'   # a second screen beside the game's, an AYN Thor's
KEPT = 'CYBERWORLD_SECOND_KEPT=1 '       # ... drawn at its pace into memory it keeps, as the 3DS's is, and its look told (secondlook)
PAGES = ('display', 'audio', 'access', 'game')


def line(page, name):
    """Options open on a page, the cursor on a line (SELECT on the title; R to the page; Down to the line)."""
    return [
        ('repeat', 'press SELECT; wait 40', 'screen~options', 3),
        ('repeat', 'press R; wait 20', f'screen=options-{page}', 3),
        ('repeat', 'press DOWN; wait 6', f'line={name}', 10),
    ]


def kept(page, name, came, press, value, start=TITLE):
    """A line as it came, turned by `press`, and the same after a restart."""
    return [
        *line(page, name),
        ('expect', f'value={came}'),
        ('do', press + '; wait 6'),
        ('expect', f'value={value}'),
        ('do', 'press B; wait 20'),
        ('expect', 'screen=title'),
        ('restart', start),
        *line(page, name),
        ('expect', f'value={value}'),
    ]


# page, line, as it comes, the presses, the value then (Left and Right step,
# A goes round; the levels stop at their ends)
LINES = [
    ('display', 'scale', 'Auto', 'press RIGHT', 'Integer'),
    ('display', 'smooth', 'Off', 'press A', 'On'),
    ('display', 'colour', 'Off', 'press RIGHT; wait 6; press RIGHT', 'VBA'),
    ('display', 'blend', 'Off', 'press RIGHT', 'Simple'),
    ('display', 'lcd3x', 'Off', 'press A', 'On'),
    ('display', 'depth', 'Off', 'press RIGHT', 'On'),
    ('display', 'tilt', 'Off', 'press A', 'On'),
    ('display', 'jackin', 'Endless', 'press LEFT', 'BN4'),
    ('audio', 'music', '10', 'press LEFT; wait 6; press LEFT; wait 6; press LEFT', '7'),
    ('audio', 'effects', '10', 'press A', 'Off'),               # (A from the loudest: round to Off)
    ('audio', 'output', 'Speakers', 'press RIGHT', 'Headphones'),
    ('audio', 'sound', 'GBA', 'press LEFT', 'mGBA'),            # (Left from the first: round to the last)
    ('access', 'damage_taken', '100%', 'press RIGHT; wait 6; press RIGHT', '50%'),
    ('access', 'damage_dealt', '100%', 'press LEFT', '300%'),
    ('access', 'hp_after_battle', 'As it is', 'press A', 'Full'),
    ('access', 'after_defeat', 'Run ends', 'press RIGHT', 'Last save'),
    ('access', 'healing_prices', 'Rising', 'press A', 'Flat'),
    ('access', 'random_battles', 'All', 'press LEFT', 'None'),
    ('access', 'battle_speed', '100%', 'press RIGHT', '90%'),
    ('access', 'colour_filter', 'Off', 'press RIGHT', 'Protan'),
    ('access', 'flashes', 'Full', 'press A', 'Soft'),
    ('access', 'shaking', 'Full', 'press RIGHT', 'Off'),
    ('game', 'fast', '3x', 'press RIGHT', '4x'),
    ('game', 'run', 'Hold B', 'press RIGHT', 'Always'),
    ('game', 'reach', 'BN6', 'press RIGHT', 'Wide'),
    ('game', 'ophud', 'Detailed', 'press RIGHT', 'Simple'),
]

MANY = {
    **{f'{name}-kept': dict(START=TITLE, STEPS=kept(page, name, came, press, value)) for page, name, came, press, value in LINES},
    'display-reset': dict(START=TITLE, STEPS=[
        *line('display', 'tilt'), ('do', 'press RIGHT; wait 6'),
        *line('display', 'jackin'), ('do', 'press LEFT; wait 6; press START; wait 6; press B; wait 6'),
        ('expect', 'value=BN4'),
        ('do', 'press START; wait 6; press LEFT; wait 6; press A; wait 6'),
        ('expect', 'value=Endless'),
        *line('display', 'tilt'), ('expect', 'value=Off'),
    ]),
    # (every line of it, the ones that play and the picture's, and no other page's)
    'access-reset': dict(START=TITLE, STEPS=[
        *line('display', 'tilt'), ('do', 'press RIGHT; wait 6'),
        *line('access', 'damage_taken'), ('do', 'press RIGHT; wait 6'),
        *line('access', 'shaking'), ('do', 'press RIGHT; wait 6; press START; wait 6; press LEFT; wait 6; press A; wait 6'),
        ('expect', 'value=Full'),
        ('restart', TITLE), *line('access', 'damage_taken'), ('expect', 'value=100%'), *line('access', 'shaking'), ('expect', 'value=Full'),
        *line('display', 'tilt'), ('expect', 'value=On'),
    ]),
    # Colour filter's strength has a line once there is a filter, both kept and both put back; the second screen takes the filter
    # at once, whatever 2nd screen filter is set to
    'colour-filter-strength': dict(START=KEPT + TWO, STEPS=[
        *line('access', 'colour_filter'), ('do', 'press DOWN; wait 6'), ('expect', 'line=flashes'), ('expect', 'secondlook=off'),
        ('do', 'press UP; wait 6; press RIGHT; wait 6; press RIGHT; wait 6'), ('expect', 'value=Deutan'), ('expect', 'secondlook~off filter'),
        ('do', 'press DOWN; wait 6'), ('expect', 'line=colour_filter_strength'), ('expect', 'value=100%'),
        ('do', 'press RIGHT; wait 6; press RIGHT; wait 6'), ('expect', 'value=50%'),
        ('restart', KEPT + TWO), ('do', 'wait 30'), ('expect', 'secondlook~off filter'),
        *line('access', 'colour_filter'), ('expect', 'value=Deutan'), ('do', 'press DOWN; wait 6'), ('expect', 'value=50%'),
        ('do', 'press START; wait 6; press LEFT; wait 6; press A; wait 6'), ('expect', 'line=flashes'), ('expect', 'secondlook=off'), ('expect', 'secondlook!~filter'),
        ('do', 'press UP; wait 6'), ('expect', 'line=colour_filter'), ('expect', 'value=Off'),
    ]),
    # a pad's own Start asks for the page's defaults, as the strip says, and turns no value
    'a-pads-start': dict(START=TITLE + ' --pad xbox', STEPS=[
        *line('display', 'scale'), ('do', 'press PAD.dpright; wait 6'), ('expect', 'value=Integer'),
        ('do', 'press PAD.start; wait 6'), ('expect', 'defaults=no'), ('expect', 'value=Integer'),
        ('do', 'press PAD.dpleft; wait 6; press PAD.start; wait 6'), ('expect', 'value=Auto'),
    ]),
    # a controller's line (a virtual one, --pad): Vibration
    'vibration-kept': dict(START=TITLE + ' --pad xbox', STEPS=kept('audio', 'vibration', 'Medium', 'press RIGHT', 'Strong', TITLE + ' --pad xbox')),
    # a second screen's line, Chip select: kept, put back by START's question, and not there without the screen
    'chips-kept': dict(START=TWO, STEPS=kept('display', 'chips', 'Main screen', 'press RIGHT', '2nd screen', TWO)),
    'chips-reset': dict(START=TWO, STEPS=[
        *line('display', 'chips'), ('do', 'press A; wait 6'), ('expect', 'value=2nd screen'),
        ('do', 'press START; wait 6; press LEFT; wait 6; press A; wait 6'), ('expect', 'value=Main screen'),
    ]),
    'chips-asks-for-a-second-screen': dict(START=TITLE, STEPS=[
        *line('display', 'tilt'), ('do', 'press DOWN; wait 6'), ('expect', 'line=jackin'),
        ('restart', TWO), *line('display', 'tilt'), ('do', 'press DOWN; wait 6'), ('expect', 'line=chips'),
    ]),
    # ... and 2nd screen filter, Colour correction and LCD 3x on it too: the same three
    'filter-kept': dict(START=TWO, STEPS=kept('display', 'second', 'Off', 'press A', 'On', TWO)),
    'filter-reset': dict(START=TWO, STEPS=[
        *line('display', 'second'), ('do', 'press RIGHT; wait 6'), ('expect', 'value=On'),
        ('do', 'press START; wait 6; press LEFT; wait 6; press A; wait 6'), ('expect', 'value=Off'),
    ]),
    'filter-asks-for-a-second-screen': dict(START=TITLE, STEPS=[
        *line('display', 'lcd3x'), ('do', 'press DOWN; wait 6'), ('expect', 'line=depth'),
        ('restart', TWO), *line('display', 'lcd3x'), ('do', 'press DOWN; wait 6'), ('expect', 'line=second'),
    ]),
    # ... what those lines are set to shows on the second screen with the filter on alone, and at once, the title held under Options
    'filter-follows': dict(START=KEPT + TWO, STEPS=[
        *line('display', 'colour'), ('do', 'press RIGHT; wait 6'), ('expect', 'value=GBA'), ('expect', 'secondlook=off'),
        *line('display', 'second'), ('do', 'press A; wait 3'), ('expect', 'secondlook=gba'), ('expect', 'secondlook!~lcd3x'),
        *line('display', 'lcd3x'), ('do', 'press A; wait 3'), ('expect', 'secondlook~gba lcd3x'),
        *line('display', 'colour'), ('do', 'press RIGHT; wait 3'), ('expect', 'secondlook~vba lcd3x'),
        *line('display', 'second'), ('do', 'press A; wait 3'), ('expect', 'secondlook=off'), ('expect', 'secondlook!~lcd3x'),
    ]),
    # ... and in a run, from the PET's Options: the PET's own panel under it, then the map's
    'filter-in-a-run': dict(START=KEPT + 'pet/options --dev settings --second-size 320x240', STEPS=[
        ('repeat', 'press DOWN; wait 6', 'line=colour', 8), ('do', 'press RIGHT; wait 6'), ('expect', 'value=GBA'),
        ('repeat', 'press DOWN; wait 6', 'line=second', 8), ('expect', 'secondlook=off'), ('do', 'press A; wait 3'), ('expect', 'secondlook=gba'),
        ('do', 'press B; wait 40'), ('expect', 'screen=pet'), ('do', 'press B; wait 90'), ('expect', 'secondlook=gba'),
    ]),
    # the levels stop at their ends by Left and Right: no leap from silence to the loudest
    'levels-stop-at-their-ends': dict(START=TITLE, STEPS=[
        *line('audio', 'music'),
        ('do', 'press RIGHT; wait 6'),
        ('expect', 'value=10'),
        ('do', 'press A; wait 6'),
        ('expect', 'value=Off'),
        ('do', 'press LEFT; wait 6'),
        ('expect', 'value=Off'),
        ('do', 'press RIGHT; wait 6'),
        ('expect', 'value=1'),
    ]),
    # START asks before it puts a page back: No (the cursor's answer) and B keep it, Yes puts
    # the page's lines back as they came, the other pages' left alone, and that is kept too
    'defaults-ask-first': dict(START=TITLE, STEPS=[
        *line('audio', 'output'),
        ('do', 'press RIGHT; wait 6'),
        *line('audio', 'music'),
        ('do', 'press LEFT; wait 6'),
        ('expect', 'value=9'),
        *line('display', 'colour'),
        ('do', 'press RIGHT; wait 6'),
        ('expect', 'value=GBA'),
        *line('audio', 'music'),
        ('do', 'press START; wait 6'),
        ('expect', 'defaults=no'),
        ('do', 'press A; wait 6'),                # No
        ('expect', 'value=9'),
        ('do', 'press START; wait 6; press LEFT; wait 6'),
        ('expect', 'defaults=yes'),
        ('do', 'press B; wait 6'),                # B: no, whatever the cursor is on
        ('expect', 'value=9'),
        ('expect', 'screen=options-audio'),
        ('do', 'press START; wait 6; press LEFT; wait 6; press A; wait 6'),
        ('expect', 'value=10'),
        *line('audio', 'output'),
        ('expect', 'value=Speakers'),
        *line('display', 'colour'),
        ('expect', 'value=GBA'),                  # another page's line: not this START's
        ('do', 'press B; wait 20'),
        ('restart', TITLE),
        *line('audio', 'music'),
        ('expect', 'value=10'),
        *line('audio', 'output'),
        ('expect', 'value=Speakers'),
        *line('display', 'colour'),
        ('expect', 'value=GBA'),
    ]),
    # L and R turn the pages round; opened again, Options is on the page and the line it was left on
    'pages-and-the-place-left': dict(START=TITLE, STEPS=[
        ('repeat', 'press SELECT; wait 40', 'screen~options', 3),
        *[step for page in (*PAGES, PAGES[0]) for step in (('expect', f'screen=options-{page}'), ('do', 'press R; wait 20'))],
        *[step for page in ('audio', 'display', 'game', 'access', 'audio') for step in (('expect', f'screen=options-{page}'), ('do', 'press L; wait 20'))],
        ('do', 'press R; wait 20'),
        ('expect', 'screen=options-audio'),
        ('repeat', 'press DOWN; wait 6', 'line=output', 8),
        ('do', 'press B; wait 20'),
        ('expect', 'screen=title'),
        ('do', 'press SELECT; wait 40'),
        ('expect', 'screen=options-audio'),
        ('expect', 'line=output'),
    ]),
    # a finger: each tab shows its page to its very ends (they are as wide as their names), a line turns, DEFAULT asks and Yes answers
    # (at three pixels to one: Access's left end, its second line, Game's left end, Audio's right end, Access's right end, DEFAULT, Yes)
    'by-touch': dict(START=TITLE + ' --size 720x480 --taps 900:386,78;960:600,189;1020:542,78;1080:366,78;1140:520,78;1200:612,285;1260:117,429', STEPS=[
        ('repeat', 'press SELECT; wait 40', 'screen~options', 3), ('expect', 'screen=options-display'),
        ('until', 'screen=options-access', 900), ('until', 'value=150%', 90), ('expect', 'line=damage_dealt'),
        ('until', 'screen=options-game', 90), ('until', 'screen=options-audio', 90), ('until', 'screen=options-access', 90), ('expect', 'value=150%'),
        ('until', 'defaults=no', 90), ('until', 'value=100%', 90), ('expect', 'line=damage_dealt'),
    ]),
    # the Game page's Controls line opens the controls screen, B back to the page
    'controls-line': dict(START=TITLE, STEPS=[
        *line('game', 'controls'),
        ('expect', 'value=-'),
        ('do', 'press A; wait 40'),
        ('expect', 'screen=controls'),
        ('do', 'press B; wait 20'),
        ('expect', 'screen=options-game'),
    ]),
    # in a run the PET's last row is the same Options: a line turned there holds on the title after a quit
    'from-the-pet-in-a-run': dict(START='pet/options --dev settings', STEPS=[
        ('expect', 'screen=options-display'),
        ('expect', 'scene=emu'),
        ('repeat', 'press DOWN; wait 6', 'line=colour', 8),
        ('expect', 'value=Off'),
        ('do', 'press RIGHT; wait 6'),
        ('expect', 'value=GBA'),
        ('do', 'press B; wait 40'),
        ('expect', 'screen=pet'),                 # back in the PET, the run going on
        ('restart', TITLE),
        *line('display', 'colour'),
        ('expect', 'value=GBA'),
    ]),
    # ... and one turned on the title is the PET's in the next run
    'the-titles-setting-in-the-pet': dict(START=TITLE, STEPS=[
        *line('audio', 'sound'),
        ('do', 'press RIGHT; wait 6'),
        ('expect', 'value=Soft'),
        ('do', 'press B; wait 20'),
        ('restart', 'pet/options --dev settings'),
        ('repeat', 'press R; wait 20', 'screen=options-audio', 3),
        ('repeat', 'press DOWN; wait 6', 'line=sound', 8),
        ('expect', 'value=Soft'),
    ]),
}
