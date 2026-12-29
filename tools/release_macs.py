#!/usr/bin/env python3
"""The files of a release that only a Mac builds, added to it once they are
built (.github/workflows/macs.yml). GitHub is often out of Macs for hours, so
a release is published without them: the macOS app, the iPhone and iPad app
and the server for both kinds of Mac. Until they are in, the top of its page
says what is still being built, and AltStore's source stays the last
release's, whose app it names.

    python3 tools/release_macs.py note vX.Y.Z NOTES.md       # says on top of the notes what is still being built
    python3 tools/release_macs.py add vX.Y.Z build/release   # that folder's Mac files, where the release lacks them

`add` waits until the release is published and uploads what it lacks. Then
it brings in step what names these files: altstore-source.json, SHA256SUMS.txt
and the note on the page. All three are made from what the release holds, so
it can run again at any time, and what a broken-off run left is put right by
the next. Two at once would write the same three files, so the workflow lets
them take turns. With the commit the files were built from in BUILT, it stops
where the tag has moved since.
"""
import datetime
import hashlib
import json
import os
import re
import subprocess
import sys
import tempfile
import time

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(ROOT, 'tools'))
import altstore_source  # noqa: E402
from release_notes import REPO  # noqa: E402
from site_versions import version_key  # noqa: E402

IPA = 'cyberworld-endless.ipa'
# (each file, and what the note on the release's page calls it)
MACS = {
    'cyberworld-endless-macos.dmg': 'the Mac app',
    'cyberworld-endless-macos.zip': 'the Mac app',
    IPA: 'the iPhone and iPad app',
    'cyberworld-server-macos-arm64.zip': 'the server for Macs with Apple silicon',
    'cyberworld-server-macos-x86_64.zip': 'the server for Macs with Intel',
}
SERVERS = [n for n in MACS if n.startswith('cyberworld-server-')]
SUMS = 'SHA256SUMS.txt'
SOURCE = 'altstore-source.json'
START, END = '<!-- macs -->', '<!-- /macs -->'
WAIT = 90 * 60   # Release takes about 20 minutes, a rerun of it as long again
LOOK = 30


class Failed(Exception):
    """GitHub did not do what it was asked, three times over"""


def gh(*args):
    for pause in (5, 30, 0):
        out = subprocess.run(['gh', *args], capture_output=True, text=True, encoding='utf-8')
        if out.returncode == 0:
            return out.stdout
        if 'not found' in out.stderr or not pause:
            break
        time.sleep(pause)
    raise Failed(f'gh {" ".join(args[:3])}: {out.stderr.strip()}')


class GitHub:
    """What this tool asks of GitHub, through gh"""

    def release(self, tag):
        """The published release's notes and files, a file's SHA-256 and size under its name; None while there is none.
        A file GitHub has not got whole is none."""
        try:
            d = json.loads(gh('release', 'view', tag, '--repo', REPO, '--json', 'isDraft,body,assets'))
        except Failed as e:
            if 'release not found' in str(e):
                return None
            raise
        if d['isDraft']:
            return None
        return {'notes': d['body'], 'files': {a['name']: {'sha256': (a.get('digest') or '').removeprefix('sha256:'), 'size': a['size']}
                                              for a in d['assets'] if a['state'] == 'uploaded'}}

    def releases(self):
        """The newest published releases, no pre-release: (tag, the names of its files)"""
        found = json.loads(gh('api', f'repos/{REPO}/releases?per_page=30'))
        return [(r['tag_name'], {a['name'] for a in r['assets']}) for r in found if not r['draft'] and not r['prerelease']]

    def commit(self, tag):
        return gh('api', f'repos/{REPO}/commits/refs/tags/{tag}', '--jq', '.sha').strip()

    def read(self, tag, name):
        return gh('release', 'download', tag, '--repo', REPO, '--pattern', name, '--output', '-')

    def upload(self, tag, paths):
        gh('release', 'upload', tag, *paths, '--repo', REPO, '--clobber')

    def write_notes(self, tag, text):
        with tempfile.TemporaryDirectory() as tmp:
            path = os.path.join(tmp, 'NOTES.md')
            with open(path, 'w', encoding='utf-8', newline='') as f:
                f.write(text)
            gh('release', 'edit', tag, '--repo', REPO, '--notes-file', path)


def sha256(path):
    digest = hashlib.sha256()
    with open(path, 'rb') as f:
        for block in iter(lambda: f.read(1 << 20), b''):
            digest.update(block)
    return digest.hexdigest()


def read_sums(text):
    """SHA256SUMS.txt's name -> SHA-256"""
    return {m.group(2): m.group(1) for m in re.finditer(r'^([0-9a-f]{64}) [ *](\S.*)$', text, re.M)}


def last_with(github, names, tag):
    """The newest release before this one that has all these files; None without one"""
    for other, files in sorted(((t, f) for t, f in github.releases() if re.fullmatch(r'v\d+\.\d+\.\d+', t)),
                               key=lambda r: version_key(r[0][1:]), reverse=True):
        if version_key(other[1:]) < version_key(tag[1:]) and names <= files:
            return other
    return None


def note(missing, last=None):
    """What the top of a release's page says while these files are being built; '' once none is"""
    if not missing:
        return ''
    names = list(dict.fromkeys(what for name, what in MACS.items() if name in missing))
    if all(n in missing for n in SERVERS):
        names = [n for n in names if n not in [MACS[s] for s in SERVERS]] + ['the server for Macs']
    one = len(names) == 1
    what = names[0] if one else ', '.join(names[:-1]) + ' and ' + names[-1]
    text = f'**Still being built:** {what}. ' + ('It comes here on its own.' if one else 'They come here on their own.')
    if last:
        text += f' Until then, [{last[1:]}](https://github.com/{REPO}/releases/tag/{last}) has the last ' + ('one.' if one else 'ones.')
    return f'{START}\n> [!NOTE]\n> {text}\n{END}\n\n'


def with_note(notes, said):
    """The notes with this note on top, and no earlier one"""
    return said + re.sub(re.escape(START) + r'.*?' + re.escape(END) + r'\s*', '', notes, flags=re.S)


def published(github, tag, wait=WAIT, sleep=time.sleep):
    """The release once it is out: it is built beside these files, and can take longer"""
    waited = 0
    while True:
        try:
            release = github.release(tag)
        except Failed as e:
            print(e, flush=True)
            release = None
        if release:
            return release
        if waited >= wait:
            sys.exit(f'{tag}: not published after {wait // 60} minutes, nothing added')
        if not waited:
            print(f'{tag}: not published yet, waiting for it', flush=True)
        sleep(LOOK)
        waited += LOOK


def in_step(github, tag, release):
    """AltStore's source, the checksums and the note, made from what the release holds"""
    files = release['files']
    with tempfile.TemporaryDirectory() as tmp:
        written = []

        def write(name, text):
            path = os.path.join(tmp, name)
            with open(path, 'w', encoding='utf-8', newline='') as f:
                f.write(text)
            written.append(path)
            return sha256(path)
        # (the other files' sums are Release's own, taken before it uploaded them)
        sums = read_sums(github.read(tag, SUMS)) if SUMS in files else {n: f['sha256'] for n, f in files.items()}
        now = {**sums, **{n: files[n]['sha256'] for n in [*MACS, SOURCE] if n in files}}
        if IPA in files and (SOURCE not in files or altstore_source.release_of(json.loads(github.read(tag, SOURCE))) != tag):
            source = altstore_source.source(tag, files[IPA]['size'], altstore_source.today())
            now[SOURCE] = write(SOURCE, json.dumps(source, indent=2) + '\n')
        if now != sums or SUMS not in files:
            write(SUMS, ''.join(f'{digest}  {name}\n' for name, digest in now.items()))
        if written:
            github.upload(tag, written)
            print(f'{tag}: {", ".join(os.path.basename(p) for p in written)} brought in step')
    missing = {n for n in MACS if n not in files}
    notes = with_note(release['notes'], note(missing, last_with(github, missing, tag) if missing else None))
    if notes != release['notes']:
        github.write_notes(tag, notes)
        print(f'{tag}: its page says ' + (f'{len(missing)} of {len(MACS)} files are still being built' if missing else 'nothing is missing any more'))
    return missing


def add(github, tag, folder, built='', wait=WAIT, sleep=time.sleep):
    """The folder's Mac files the release lacks, into it; what it lacks after that"""
    release = published(github, tag, wait, sleep)
    if built and github.commit(tag) != built:
        sys.exit(f'{tag}: the tag has moved since these files were built from {built}, nothing added')
    new = {n: os.path.join(folder, n) for n in MACS if n not in release['files'] and os.path.isfile(os.path.join(folder, n))}
    if new:
        github.upload(tag, list(new.values()))
        release = github.release(tag)
        broken = [n for n, path in new.items() if release['files'].get(n, {}).get('sha256') != sha256(path)]
        if broken:
            sys.exit(f'{tag}: {", ".join(broken)} did not arrive whole')
    print(f'{tag}: ' + (', '.join(new) + ' added' if new else 'nothing new to add'))
    missing = in_step(github, tag, release)
    print(f'{tag}: ' + ('still without ' + ', '.join(n for n in MACS if n in missing) if missing else 'every Mac file is there'))
    return missing


def main():
    args = sys.argv[1:]
    if '-h' in args or '--help' in args:
        print(__doc__)
        return
    if len(args) != 3 or args[0] not in ('note', 'add') or not re.fullmatch(r'v\d+\.\d+\.\d+', args[1]):
        sys.exit(__doc__)
    what, tag, path = args
    github = GitHub()
    if what == 'add':
        add(github, tag, path, os.environ.get('BUILT', ''))
        return
    try:
        last = last_with(github, set(MACS), tag)
    except Failed as e:   # (the release goes out all the same)
        print(e, file=sys.stderr)
        last = None
    with open(path, encoding='utf-8') as f:
        notes = f.read()
    with open(path, 'w', encoding='utf-8') as f:
        f.write(with_note(notes, note(set(MACS), last)))


if __name__ == '__main__':
    try:
        main()
    except Failed as e:
        sys.exit(str(e))
