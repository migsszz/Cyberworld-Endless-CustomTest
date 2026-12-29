#!/usr/bin/env python3
"""tools/release_macs.py, which adds a release's Mac files after it is out (docs/code/platforms.md, The Macs), on a
made-up GitHub: each file in as it is built with the checksums, AltStore's source and the page's note in step, a
release not out yet waited for, a tag moved meanwhile, a file cut short on its way, and a run that broke off halfway
put right by the next. Nothing is asked of the real one. build.py test runs it."""
import contextlib
import hashlib
import io
import json
import os
import shutil
import sys
import tempfile
import unittest

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(ROOT, 'tools'))
import altstore_source  # noqa: E402
import itch  # noqa: E402
import release_macs as rm  # noqa: E402

DMG, ZIP, IPA, ARM, INTEL = rm.MACS
NOTES = '<h2 align="center">Hotfix 1.2.4</h2>\n\nWhat is new.'
OTHERS = {'cyberworld-endless.apk': b'the android app', 'update.json': b'{}'}


def sha(data):
    return hashlib.sha256(data).hexdigest()


def source_of(tag):
    return (json.dumps(altstore_source.source(tag, 5, '2026-12-28T00:00:00Z'), indent=2) + '\n').encode()


class MadeUpGitHub:
    """A repository's releases in memory, answered as rm.GitHub answers"""

    def __init__(self, tag='v1.2.4', last='v1.2.3'):
        self.files = {last: {**OTHERS, **{n: b'the last ' + n.encode() for n in rm.MACS}, rm.SOURCE: source_of(last)}}
        self.notes = {last: NOTES}
        self.commits = {tag: 'c0ffee'}
        self.asked, self.written = 0, []
        self.out_after = 0        # how often it is asked for the release before it is out
        self.errors = 0           # how many of the first questions end in an error of GitHub's own
        self.cut = None           # a file that arrives cut short
        self.publish(tag)

    def publish(self, tag):
        """As release.yml does: no Mac file, the last release's source, the note on top"""
        files = {**OTHERS, rm.SOURCE: self.files['v1.2.3'][rm.SOURCE]}
        files[rm.SUMS] = ''.join(f'{sha(d)}  {n}\n' for n, d in files.items()).encode()
        self.files[tag] = files
        self.notes[tag] = rm.with_note(NOTES, rm.note(set(rm.MACS), 'v1.2.3'))

    def release(self, tag):
        self.asked += 1
        if self.asked <= self.errors:
            raise rm.Failed('HTTP 502')
        if self.asked <= self.out_after:
            return None
        return {'notes': self.notes[tag], 'files': {n: {'sha256': sha(d), 'size': len(d)} for n, d in self.files[tag].items()}}

    def releases(self):
        return [('nightly', set())] + [(t, set(f)) for t, f in self.files.items()]

    def commit(self, tag):
        return self.commits[tag]

    def read(self, tag, name):
        return self.files[tag][name].decode()

    def upload(self, tag, paths):
        for path in paths:
            name = os.path.basename(path)
            with open(path, 'rb') as f:
                data = f.read()
            self.files[tag][name] = data[:3] if name == self.cut else data
            self.written.append(name)

    def write_notes(self, tag, text):
        self.notes[tag] = text
        self.written.append('notes')


class Macs(unittest.TestCase):
    TAG = 'v1.2.4'

    def setUp(self):
        self.github = MadeUpGitHub()
        self.folder = tempfile.mkdtemp(prefix='macs-test-')
        self.slept = 0

    def tearDown(self):
        shutil.rmtree(self.folder, ignore_errors=True)

    def built(self, *names):
        for name in names:
            with open(os.path.join(self.folder, name), 'wb') as f:
                f.write(b'the new ' + name.encode())

    def sleep(self, seconds):
        self.slept += seconds

    def add(self, **more):
        said = io.StringIO()
        with contextlib.redirect_stdout(said):
            missing = rm.add(self.github, self.TAG, self.folder, sleep=self.sleep, **more)
        self.said = said.getvalue()
        return missing

    def page(self):
        return self.github.notes[self.TAG]

    def files(self):
        return self.github.files[self.TAG]

    def held_to_its_sums(self):
        """Every file but the sums' own is in the sums, and is what they say"""
        files = self.files()
        self.assertEqual(rm.read_sums(files[rm.SUMS].decode()), {n: sha(d) for n, d in files.items() if n != rm.SUMS})

    def source(self):
        return altstore_source.release_of(json.loads(self.files()[rm.SOURCE]))

    def test_each_file_as_it_is_built(self):
        self.assertIn('the Mac app, the iPhone and iPad app and the server for Macs. They come here on their own. Until then, '
                      f'[1.2.3](https://github.com/{rm.REPO}/releases/tag/v1.2.3) has the last ones.', self.page())
        self.built(DMG, ZIP)
        self.assertEqual(self.add(built='c0ffee'), {IPA, ARM, INTEL})
        self.assertEqual(self.files()[DMG], b'the new ' + DMG.encode())
        self.assertIn('**Still being built:** the iPhone and iPad app and the server for Macs. They', self.page())
        self.assertEqual(self.source(), 'v1.2.3', "the last release's app, until this one's is in")
        self.held_to_its_sums()

        self.built(IPA)
        self.assertEqual(self.add(), {ARM, INTEL})
        self.assertIn('**Still being built:** the server for Macs. It comes here on its own. Until then, ', self.page())
        self.assertEqual(self.source(), self.TAG)
        self.assertEqual(json.loads(self.files()[rm.SOURCE])['apps'][0]['size'], len(self.files()[IPA]))
        self.held_to_its_sums()

        self.built(ARM)
        self.assertEqual(self.add(), {INTEL})
        self.assertIn('the server for Macs with Intel. It', self.page())
        self.built(INTEL)
        self.assertEqual(self.add(), set())
        self.assertEqual(self.page(), NOTES, 'the notes as they were written, the note gone')
        self.assertIn('every Mac file is there', self.said)
        self.held_to_its_sums()

        # (nothing left to do: nothing written)
        self.github.written.clear()
        self.assertEqual(self.add(), set())
        self.assertEqual(self.github.written, [])

    def test_a_file_the_release_has_is_left_alone(self):
        self.built(DMG, ZIP)
        self.add()
        first = self.files()[DMG]
        with open(os.path.join(self.folder, DMG), 'wb') as f:
            f.write(b'built a second time')
        self.github.written.clear()
        self.add()
        self.assertEqual(self.files()[DMG], first)
        self.assertEqual(self.github.written, [])

    def test_waits_for_the_release(self):
        self.built(DMG, ZIP)
        self.github.errors, self.github.out_after = 2, 5
        self.assertEqual(self.add(), {IPA, ARM, INTEL})
        self.assertEqual(self.slept, 5 * rm.LOOK)
        self.assertIn(DMG, self.files())

    def test_gives_up_on_a_release_that_never_comes(self):
        self.built(DMG, ZIP)
        self.github.out_after = 10 ** 6
        with self.assertRaises(SystemExit) as stop:
            self.add(wait=10 * 60)
        self.assertIn('not published after 10 minutes, nothing added', str(stop.exception))
        self.assertEqual((self.slept, self.github.written), (10 * 60, []))

    def test_a_tag_moved_meanwhile(self):
        self.built(DMG, ZIP)
        with self.assertRaises(SystemExit) as stop:
            self.add(built='an earlier commit')
        self.assertIn('the tag has moved', str(stop.exception))
        self.assertEqual(self.github.written, [])

    def test_a_file_cut_short_on_its_way(self):
        self.built(DMG, ZIP)
        self.github.cut = DMG
        with self.assertRaises(SystemExit) as stop:
            self.add()
        self.assertIn(f'{DMG} did not arrive whole', str(stop.exception))
        self.assertNotIn(DMG, self.files()[rm.SUMS].decode())

    def test_what_a_broken_off_run_left(self):
        # (the IPA is in, and nothing that names it; then the sums are gone too)
        self.files()[IPA] = b'an ipa'
        self.assertEqual(self.add(), {DMG, ZIP, ARM, INTEL})
        self.assertEqual(self.source(), self.TAG)
        self.assertNotIn('iPhone', self.page())
        self.held_to_its_sums()
        del self.files()[rm.SUMS], self.files()[rm.SOURCE]
        self.add()
        self.assertEqual(self.source(), self.TAG)
        self.held_to_its_sums()

    def test_the_other_files_keep_the_sums_release_took(self):
        wrong = self.files()['cyberworld-endless.apk'] = b'not what Release built'
        self.built(DMG, ZIP)
        self.add()
        self.assertNotIn(sha(wrong), self.files()[rm.SUMS].decode())

    def test_the_note(self):
        self.assertEqual(rm.note(set()), '')
        one = rm.note({IPA})
        self.assertIn('> **Still being built:** the iPhone and iPad app. It comes here on its own.\n', one)
        self.assertNotIn('Until then', one)
        for notes in (NOTES, NOTES.replace('\n', '\r\n')):
            twice = rm.with_note(rm.with_note(notes, rm.note(set(rm.MACS))), one)
            self.assertEqual(twice, one + notes)
            self.assertEqual(rm.with_note(twice, ''), notes)
        # (the release named is the newest before this one with all of them)
        self.github.files['v1.2.2'] = dict(self.github.files['v1.2.3'])
        self.github.files['v1.10.0'] = dict(self.github.files['v1.2.3'])
        del self.github.files['v1.2.3'][IPA]
        self.assertEqual(rm.last_with(self.github, {DMG, IPA}, self.TAG), 'v1.2.2')
        self.assertEqual(rm.last_with(self.github, {DMG}, self.TAG), 'v1.2.3')
        self.assertIsNone(rm.last_with(self.github, {DMG}, 'v1.2.2'))

    def test_the_workflows_and_itch_name_the_same_files(self):
        def workflow(name):
            with open(os.path.join(ROOT, '.github', 'workflows', name), encoding='utf-8') as f:
                return f.read()
        for name in rm.MACS:
            self.assertNotIn(name, workflow('release.yml'), 'Release would wait for a Mac again')
        for name in ('release.yml', 'platforms.yml', 'server.yml', 'ci.yml', 'nightly.yml'):
            self.assertNotIn('macos-15', workflow(name), f'{name} would wait for a Mac again')
        macs = workflow('macs.yml')
        for name in (DMG, ZIP, IPA):
            self.assertIn('build/release/' + name, macs)
        for name in (ARM, INTEL):
            self.assertIn(name.removeprefix('cyberworld-server-').removesuffix('.zip'), macs)
        self.assertEqual({f for _, f, _ in itch.CHANNELS} & set(rm.MACS), {DMG, IPA})


if __name__ == '__main__':
    result = unittest.main(exit=False, verbosity=1)
    sys.exit(0 if result.result.wasSuccessful() else 1)
