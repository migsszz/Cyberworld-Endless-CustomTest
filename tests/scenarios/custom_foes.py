"""The player's own characters met in a run (docs/game/meta/custom-crosses.md,
Met in a run), from custom_crosses.py's made-up mods: one in a guardian's
place, in a tournament's round and on a liberation's board, each fighting
as MegaMan does in his own body, with the panels of a blade lit before it
falls; and one who comes to a board as an ally, with what his mod has
built in."""

from custom_crosses import FOLDER, LIMA

GOLF = {'crosses.txt': f'folder {FOLDER}\nplay Golf\n'}
# (the Mods page's switches apart: an enemy alone, one to play as alone)
FOE = {'crosses.txt': f'folder {FOLDER}\nfoes\nfoe Lima\n'}
PLAYED = {'crosses.txt': f'folder {FOLDER}\nplay Lima\nfoes\n'}
# (an encounter: a foe of his own making, no character)
NOVA = {'crosses.txt': f'folder {FOLDER}\nfoes\nfoe Nova\n'}
NONE = {'crosses.txt': f'folder {FOLDER}\n'}
# (to the guardian's arena, past its words, up to him and his)
ARENA = [('until', 'screen=map', 1200), ('do', 'mash A 200; wait 40; by arena; wait 60; mash A 120; wait 40; by arena; wait 90; mash A 90; wait 60'),
         ('do', 'by arena; wait 5; hold AHEAD 90; wait 20'), ('repeat', 'mash A 30', 'phase=custom', 60)]
FIGHT = ('repeat', 'press START; wait 10; press A; wait 60', 'phase=fight')


def guardian(depth, dev, steps, files=LIMA):
    return dict(START=f'--scene emu --seed 6 --run-depth {depth} --dev quiet,hp=900,ownfoe=1,{dev}', FILES=files, STEPS=ARENA + steps)


MANY = {
    # (Lima's saber: its panels lit, then a WideSwrd's blow; deleted, the guardian's data is given)
    'guardian': guardian(6, 'quiet', [
        ('expect', 'guardian~Lima'), FIGHT, ('expect', 'rivalnavi~Lima hp '), ('until', 'rivalnavi~aims', 1500), ('do', 'wait 4; shot; wait 120'), ('expect', 'hp<830'),
        ('do', 'wipe'), ('until', 'phase=results', 900), ('repeat', 'press A; wait 30', 'data=waiting|data=fresh|data=opening', 60)]),
    # (struck as he takes aim he has to begin again; spared and out of reach, MegaMan loses a plain shot's point at most)
    'warned': guardian(6, 'quiet', [
        FIGHT, ('until', 'rivalnavi~aims', 1500), ('do', 'press LEFT; wait 130; shot'), ('expect', 'hp>820')]),
    # (an act on, the next version of the one he stands for)
    'guardian-ex': guardian(22, 'quiet', [('expect', 'guardian~Lima'), FIGHT, ('expect', 'rivalnavi~Lima hp 1'), ('do', 'shot')]),
    # (all his mod has from his plain version on, and two kinds of chip more a version; dealt the newest first: as EX his last
    # four, as SP all six, what he holds, AreaGrab, and a barrier at half his HP)
    'moves-plain': guardian(6, 'god', [FIGHT, ('until', 'rivalkit~moves 67 ', 3000), ('expect', 'rivalkit~tier 0 shield 1 special 0 combo 1 held 3 moves 67 ')]),
    'moves-ex': guardian(12, 'god', [FIGHT, ('until', 'rivalkit~moves 12|rivalkit~moves 13|rivalkit~moves 14|rivalkit~moves 15', 3000), ('expect', 'rivalkit~tier 1 shield 1 special 0 combo 1 held 3 ')]),
    'moves-sp': guardian(60, 'god', [FIGHT, ('until', 'rivalkit~moves 48|rivalkit~moves 56|rivalkit~moves 60|rivalkit~moves 62', 3000), ('expect', 'rivalkit~tier 2 shield 1 special 0 combo 1 held 3 ')]),
    'moves-sp-guards': guardian(60, 'god', [FIGHT, ('do', 'onehit'), ('until', 'rivalkit~moves 256|rivalkit~moves 288|rivalkit~moves 304', 1500), ('do', 'wait 170; shot')]),
    # (none installed: the guardian himself)
    'none': guardian(6, 'quiet', [('expect', 'guardian~CircusMan')], NONE),
    # (lost to: the summary's cause is his name, not the guardian's whose place he has)
    'guardian-wins': guardian(6, 'hp=1', [('expect', 'guardian~Lima'), FIGHT, ('until', 'title=summary|screen=summary|scene=title', 6000), ('do', 'wait 200; shot'), ('expect', 'cause~by Lima')]),
    # (an encounter in his place, the HP his own or the guardian's, whichever is more)
    'encounter': guardian(6, 'quiet', [('expect', 'guardian~Nova'), FIGHT, ('expect', 'rivalnavi~Nova hp 700'), ('until', 'hp<900', 3000), ('do', 'shot'),
                                     ('do', 'wipe'), ('until', 'phase=results', 900), ('repeat', 'press A; wait 30', 'data=waiting|data=fresh|data=opening', 60)], NOVA),
    'encounter-sp': guardian(60, 'god', [FIGHT, ('expect', 'rivalnavi~Nova hp 1700'), ('until', 'rivalkit~tier 2 ', 3000)], NOVA),
    'enemy-alone': guardian(6, 'quiet', [('expect', 'guardian~Lima')], FOE),
    'enemy-off': guardian(6, 'quiet', [('expect', 'guardian~CircusMan')], PLAYED),
    # (and NAVI SELECT has no place for who is an enemy alone)
    'enemy-not-played': dict(START='--scene setup --dev quiet', FILES=FOE, STEPS=[('do', 'wait 40; shot'), ('expect', 'row=foot')]),
    'liberation': dict(
        START='--scene emu --seed 1 --run-depth 5 --dev dark,god,quiet,minis=3,ownfoe=1', FILES=LIMA,
        STEPS=[('until', 'screen=map', 1200), ('do', 'mash A 700; wait 60; board miniboss; wait 10; shot; press A; wait 20; press A'), ('until', 'phase=custom', 1200), ('expect', 'rivalnavi~Lima hp '),
               FIGHT, ('do', 'wipe'), ('until', 'phase=results', 900), ('repeat', 'press A; wait 30', 'miniboss5~Lima deleted', 40)]),
    # (in the second round, fought and beaten as any: the prize at the end is the last one's as ever)
    'tourney': dict(
        NEEDS=('bn4',), START='CYBERWORLD_AUTOPILOT=1 --scene emu --seed 6 --run-depth 7 --setup short,0,0,0,0,32 --dev quiet,tourney,tourneyyes,god,onehit,hp=900,ownfoe=1 --talk tourney:500', FILES=LIMA,
        STEPS=[('until', 'bracket=screen', 900), ('expect', 'chips=30'), ('until', 'round=2', 12000), ('until', 'roundfoe=Lima', 600), ('until', 'rivalnavi~Lima hp ', 3000), ('do', 'shot'),
               ('until', 'round=3', 12000), ('expect', 'roundfoe!=Lima'), ('until', 'tourneyswon=1', 12000), ('expect', 'chips=31')]),
    # (an encounter in those two)
    'encounter-liberation': dict(
        START='--scene emu --seed 1 --run-depth 5 --dev dark,god,quiet,minis=3,ownfoe=1', FILES=NOVA,
        STEPS=[('until', 'screen=map', 1200), ('do', 'mash A 700; wait 60; board miniboss; wait 10; shot; press A; wait 20; press A'), ('until', 'phase=custom', 1200), ('expect', 'rivalnavi~Nova hp '),
               FIGHT, ('do', 'wipe'), ('until', 'phase=results', 900), ('repeat', 'press A; wait 30', 'miniboss5~Nova deleted', 40)]),
    'encounter-tourney': dict(
        NEEDS=('bn4',), START='CYBERWORLD_AUTOPILOT=1 --scene emu --seed 6 --run-depth 7 --setup short,0,0,0,0,32 --dev quiet,tourney,tourneyyes,god,onehit,hp=900,ownfoe=1 --talk tourney:500', FILES=NOVA,
        STEPS=[('until', 'bracket=screen', 900), ('expect', 'chips=30'), ('until', 'round=2', 12000), ('until', 'roundfoe=Nova', 600), ('until', 'rivalnavi~Nova hp ', 3000), ('do', 'shot'),
               ('until', 'round=3', 12000), ('expect', 'roundfoe!=Nova'), ('until', 'tourneyswon=1', 12000), ('expect', 'chips=31')]),
    # (Golf joins: his armor and his larger Custom screen in his battle, MegaMan's own after it)
    'ally-programs': dict(
        START='--scene emu --seed 8 --run-depth 5 --dev dark,guests,god,quiet --setup endless,0,8,0,0,0', FILES=GOLF,
        STEPS=[('until', 'board=talk', 1200), ('repeat', 'press A; wait 20', 'board=move', 40), *[('do', 'press R; wait 30'), ('repeat', 'press A; wait 20', 'board=move', 20)] * 3, ('expect', 'inplay=Golf'),
               ('do', 'board dark; wait 5; press A; wait 20; press A'), ('until', 'phase=custom', 1200), ('expect', 'allytraits~SuperArmor'), ('expect', 'allystats=custom 7 armor 1'), ('do', 'wait 60; shot'),
               FIGHT, ('do', 'wipe'), ('until', 'phase=results', 900), ('repeat', 'press A; wait 30', 'board=move', 40), ('expect', 'allytraits=none')]),
}
