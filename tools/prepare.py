"""Prepare only inputs recorded in cmake/inputs.json. Python 3.11+."""
import argparse
import hashlib
import json
from pathlib import Path
import subprocess
import sys
import urllib.request

ROOT = Path(__file__).resolve().parents[1]
CACHE = ROOT / '.cache'
LOCK = json.loads((ROOT / 'cmake/inputs.json').read_text())
WINDOWS = sys.platform == 'win32'


def digest(path):
    with path.open('rb') as src:
        return hashlib.file_digest(src, 'sha256').hexdigest()


def verify(path, expected):
    if digest(path) != expected:
        raise ValueError(f'Input drift: {path}')


def inputs():
    for name, entry in LOCK['files'].items():
        dest = CACHE / name
        if not dest.exists():
            dest.parent.mkdir(exist_ok=True, parents=True)
            with urllib.request.urlopen(entry['url'], timeout=90) as r:
                data = r.read()
            if hashlib.sha256(data).hexdigest() != entry['sha256']:
                raise ValueError(f'Unexpected download: {name}')
            dest.write_bytes(data)
        verify(dest, entry['sha256'])


def sdk():
    folder = CACHE / 'sdk'
    lock = LOCK['sdk']

    def git(*args, cwd=folder):
        return subprocess.check_output(['git', '-c', 'core.autocrlf=false', '-c', 'core.eol=lf', *args],
                                       cwd=cwd, text=True).strip()

    if not folder.exists():
        git('clone', '--no-checkout', lock['url'], 'sdk', cwd=CACHE)
        git('checkout', '--detach', lock['revision'])
    if git('rev-parse', 'HEAD') != lock['revision']:
        raise ValueError('SDK revision drift')
    if any(line.startswith('-') for line in git('submodule', 'status', '--recursive').splitlines()):
        git('submodule', 'update', '--init', '--recursive', '--depth', '1', '--jobs', '4')
    modules = {line.split()[1] for line in git('submodule', 'status', '--recursive').splitlines()}
    if modules != lock['modules'].keys():
        raise ValueError('Unexpected SDK module set')
    for name, entry in {'': lock, **lock['modules']}.items():
        repo = folder / name
        if (git('rev-parse', 'HEAD', cwd=repo) != entry['revision']
                or git('rev-parse', 'HEAD^{tree}', cwd=repo) != entry['tree']
                or git('status', '--porcelain', '--ignored', cwd=repo)):
            raise ValueError(f'SDK drift in {repo}')
        if 'notice' in entry and name != 'tutorials':
            verify(repo / ('LICENSE' if name == 'vstgui4' else 'LICENSE.txt'), entry['notice'])


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--locked', required=True, action='store_true')
    parser.parse_args()
    if sys.version_info < (3, 11):
        parser.error('Python 3.11 or later required')
    inputs()
    sdk()
