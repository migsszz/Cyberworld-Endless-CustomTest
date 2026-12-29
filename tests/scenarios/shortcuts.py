"""The shortcuts (docs/game/shortcuts.md): Folder, SubChip and NaviCust open
those pages of the PET from the map and lead back to it, Options opens
anywhere in the run and Tilt turns Battle tilt on or off; and the screen
that gives the buttons left over by the GBA's what they do
(src/core/shortcuts.c)."""
import cw_routes
import screens_controls as controls
from liberation_board import BRIEFED, DARK

# (a way to a page and back again: its frames run through under the dark)
TO, BACK = 'wait 40', ('do', 'press B; wait 60')
FREE = ('until', 'held=none', 300)
# (a route's last chat may still be up)
READY = ('repeat', 'press A; wait 40', 'held=none', 30)
KEPT = 'hp zenny layer'
# (Options' Game page, its Shortcuts line, A; the pad the last thing used, so its tab is the one shown)
SCREEN = [
    ('repeat', 'press R; wait 20', 'screen=options-game', 4), ('repeat', 'press DOWN; wait 6', 'line=shortcuts', 12),
    ('do', 'press A; wait 20'), ('expect', 'screen=shortcuts'),
]
ON_TITLE = [('repeat', 'press SELECT; wait 40', 'screen~options', 3), *SCREEN]
PAD = [('do', 'wait 60; press PAD.dpup; wait 6'), *ON_TITLE, ('expect', 'device=controller')]


def give(button, does):
    """A button or key pressed, which puts the cursor on its row, then turned till it does this."""
    return [('do', f'press {button}; wait 6'), ('expect', 'button=' + button.split('.')[1].upper()),
            ('repeat', 'press RIGHT; wait 6', f'does={does}', 9)]


MANY = {
    'folder': dict(
        GUARDS="Folder opens MegaMan's folder from the map, a pad held all the way no matter, and B or the button itself leads back to the map.",
        START='layer',
        STEPS=[
            READY, ('keep', KEPT),
            ('do', f'press FOLDER; {TO}'), ('expect', 'screen=folder-edit'), ('expect', 'shortcut~there folder'),
            BACK, ('expect', 'screen=map'), ('expect', 'shortcut~off'), FREE,
            ('do', 'hold DOWN+FOLDER 4; hold DOWN 40; wait 30'), ('expect', 'screen=folder-edit'),
            ('do', 'press FOLDER; wait 60'), ('expect', 'screen=map'), FREE, ('same', KEPT),
            ('do', 'press START; wait 40'), ('expect', 'petmenu=at ChipFolder'),   # (the PET's own way as ever)
            ('do', 'press DOWN; wait 6'), ('expect', 'petmenu=at SubChip'),
        ]),
    'subchip-and-navicust': dict(
        GUARDS="SubChip and NaviCust open their pages at home too, and leaving either ends on the map, the NaviCust by its own question.",
        START='room',
        STEPS=[
            READY, ('do', f'press SUBCHIP; {TO}'), ('expect', 'screen=subchip'), BACK, ('expect', 'screen=town'), FREE,
            ('do', f'press NAVICUST; {TO}'), ('expect', 'screen=navicust'),
            ('do', 'press B; wait 40; press LEFT; wait 10; press A; wait 90'), ('expect', 'screen=town'), FREE,
        ]),
    'not-free': dict(
        GUARDS="Where START would open no PET the shortcuts open no page: a chat, the PET itself, a battle.",
        START='--scene emu --dev quiet',
        STEPS=[
            ('until', 'chat=open', 900), ('do', f'press FOLDER; {TO}'), ('expect', 'chat=open'), ('expect', 'shortcut~off'),
            READY, ('do', 'wait 60; press START; wait 40'), ('expect', 'screen=pet'),
            ('do', f'press NAVICUST; {TO}'), ('expect', 'screen=pet'), ('expect', 'shortcut~off'),
            ('do', 'press B; wait 60; battle; wait 240'), ('expect', 'screen=battle'),
            ('do', f'press SUBCHIP; {TO}'), ('expect', 'screen=battle'), ('expect', 'shortcut~off'),
        ]),
    'on-the-board': dict(
        GUARDS="On a dark layer's board the folder opens in MegaMan's turn and gives it back.",
        START=DARK,
        STEPS=[
            *BRIEFED, FREE, ('keep', 'board orderpoints'),
            ('do', f'press FOLDER; {TO}'), ('expect', 'screen=folder-edit'),
            BACK, ('until', 'screen=map', 120), FREE, ('same', 'board orderpoints'),
        ]),
    'options-in-battle': dict(
        GUARDS="Options opens over a battle, which waits under it, and closes by its own shortcut as by B.",
        START='battle',
        STEPS=[
            ('keep', 'gameframe hp'),
            ('do', 'press OPTIONS; wait 60'), ('expect', 'screen=options-display'),
            ('do', 'press OPTIONS; wait 1'), ('expect', 'screen=battle'),
            ('do', 'press OPTIONS; wait 20; press B; wait 20'), ('expect', 'screen=battle'), ('same', 'hp'),
        ]),
    'tilt': dict(
        GUARDS="Tilt turns Battle tilt on and off, told on the capsule on the map and seen at once in a battle.",
        START='layer',
        STEPS=[
            READY, ('expect', 'battletilt=off'), ('until', 'capsule~off', 400),
            ('do', 'press TILT; wait 30'), ('expect', 'battletilt=on'), ('expect', 'capsulesays=Battle tilt ON'),
            ('do', 'press TILT; wait 30'), ('expect', 'battletilt=off'), ('expect', 'capsulesays=Battle tilt OFF'),
            ('do', 'battle; wait 240; press TILT; wait 20'), ('expect', 'screen=battle'), ('expect', 'battletilt=on'),
        ]),
    'on-a-pads-x': dict(
        GUARDS="The Shortcuts screen gives a controller's X the folder in a run, at once, and X opens the folder from then on.",
        START='--scene emu --pad xbox --dev quiet,settings',
        STEPS=[
            ('do', cw_routes.LAYER), READY, ('do', 'press OPTIONS; wait 30; press PAD.dpup; wait 6'), *SCREEN, ('expect', 'device=controller'),
            *give('PAD.x', 'folder'), ('do', 'press PAD.b; wait 20'), ('expect', 'screen=options-game'),
            ('do', 'press PAD.b; wait 40'), ('expect', 'screen=map'), FREE,
            ('do', f'press PAD.x; {TO}'), ('expect', 'screen=folder-edit'),
            ('do', 'press PAD.x; wait 60'), ('expect', 'screen=map'),
        ]),
    'found-and-kept': dict(
        GUARDS="A button or a free key pressed on the Shortcuts screen has the cursor on its device's tab; what it does is kept over a restart; a GBA button works the screen instead.",
        START='--scene title --pad xbox --dev settings',
        STEPS=[
            *PAD, ('expect', 'button=X'), ('expect', 'does=none'), ('expect', 'buttons=5'),
            ('do', 'press PAD.righttrigger; wait 6'), ('expect', 'button=RT'), ('expect', 'does=fast'),
            *give('PAD.x', 'subchip'),
            ('do', 'press KEY.T; wait 6'), ('expect', 'device=keyboard'), ('expect', 'button=T'), ('expect', 'does=none'),
            ('do', 'press LEFT; wait 6'), ('expect', 'does=tilt'),
            ('do', 'press KEY.Q; wait 6'), ('expect', 'device=controller'),       # (Q is L: the other tab)
            ('do', 'press PAD.leftshoulder; wait 6'), ('expect', 'device=keyboard'),
            ('restart', '--scene title --pad xbox --dev settings'),
            *PAD, ('do', 'press PAD.x; wait 6'), ('expect', 'button=X'), ('expect', 'does=subchip'),
            ('do', 'press KEY.T; wait 6'), ('expect', 'button=T'), ('expect', 'does=tilt'),
        ]),
    'by-touch': dict(
        GUARDS="A finger works the Shortcuts screen: a tap on a row turns what it does, one on a tab shows that device's, one on DEFAULT asks and one on Yes answers.",
        # (at three pixels to one: X's row twice, the keyboard's tab, its third row, DEFAULT, Yes)
        START='--scene title --pad xbox --dev settings --size 720x480'
              ' --taps 900:600,129;960:600,129;1020:330,67;1080:600,207;1140:590,342;1200:110,431',
        STEPS=[
            *PAD, ('expect', 'button=X'), ('until', 'does=fast', 700), ('until', 'does=capsule', 90),
            ('until', 'device=keyboard', 90), ('until', 'button=I', 90), ('expect', 'does=folder'),
            ('until', 'defaults=no', 90), ('until', 'does=capsule', 90), ('expect', 'button=I'),
        ]),
    'as-they-came': dict(
        GUARDS="START on the Shortcuts screen, a pad's own too, asks before it puts that device's back as they came, and leaves the other's.",
        START='--scene title --pad xbox --dev settings',
        STEPS=[
            *PAD, *give('PAD.x', 'folder'), ('do', 'press PAD.y; wait 6; press LEFT; wait 6'), ('expect', 'does=fast'),
            *give('KEY.T', 'folder'), ('do', 'press PAD.x; wait 6; press PAD.start; wait 6'), ('expect', 'defaults=no'),
            ('do', 'press PAD.a; wait 6'), ('expect', 'does=folder'),
            ('do', 'press PAD.start; wait 6; press PAD.dpleft; wait 6'), ('expect', 'defaults=yes'), ('do', 'press PAD.a; wait 6'),
            ('expect', 'button=X'), ('expect', 'does=none'), ('do', 'press PAD.y; wait 6'), ('expect', 'does=capsule'),
            ('do', 'press KEY.T; wait 6'), ('expect', 'does=folder'),
        ]),
    'beside-controls': dict(
        GUARDS="A button Controls gives the GBA is taken from its shortcut, which is said, and leaves the Shortcuts screen; one it frees comes there; Controls' DEFAULTS leaves the shortcuts alone.",
        START='--scene title --pad xbox --dev settings',
        STEPS=[
            *PAD, *give('PAD.x', 'folder'), ('do', 'press PAD.b; wait 20; press UP; wait 6'), ('expect', 'line=controls'),
            ('do', 'press PAD.a; wait 40'), *controls.on('r', 'also'), ('expect', 'bound=-'),
            ('do', 'press PAD.a; wait 20; press PAD.righttrigger; wait 20'), ('expect', 'bound=RT'),
            ('expect', 'said=Taken from Fast forward, which keeps RS'),
            *controls.on('l', 'also'), ('expect', 'bound=LT'), ('do', 'press PAD.x; wait 6'), ('expect', 'bound=-'),
            ('do', 'press PAD.b; wait 20; press PAD.a; wait 20'), ('expect', 'screen=options-game'),
            ('do', 'press DOWN; wait 6; press A; wait 20; press PAD.lefttrigger; wait 6'), ('expect', 'button=LT'), ('expect', 'does=none'),
            ('do', 'press PAD.righttrigger; wait 6'), ('expect', 'device=keyboard'),    # (R's now: the other tab)
        ]),
}
