"""Pair the local Mac Makefiles Release build and its complete rebuild inputs."""
import argparse
import hashlib
from pathlib import Path
import plistlib
import shutil
import subprocess
import sys
import tarfile
import tempfile

import prepare
from prepare import ROOT, CACHE, LOCK, digest, verify

PAIR = ('mac.tar.gz', 'source.tar.gz')
BUNDLE = Path('Lattice.vst3')
EXE = BUNDLE / 'Contents/MacOS/Lattice'


def sums(root, names):
    return ''.join(f'{digest(root / name)}  {name}\n' for name in sorted(names))


def pair_sums(root):
    if not all((root / p).is_file() for p in PAIR):
        raise ValueError('Both archives are required')
    return sums(root, PAIR)


def checksums(root):
    (root / 'SHA256SUMS').write_text(pair_sums(root))


def verify_pair(root):
    if (root / 'SHA256SUMS').read_text() != pair_sums(root):
        raise ValueError('Archive changed')


def fingerprint(root, files):
    return hashlib.sha256(sums(root, files).encode()).hexdigest()


def files(folder):
    for path in folder.rglob('*'):
        if not path.is_file() or {'.git', '__pycache__'} & set(path.parts):
            continue
        if path.name != '.DS_Store' and path.suffix != '.pyc':
            if path.is_symlink():
                raise ValueError(path)
            yield path.relative_to(ROOT)


def sources():
    yield Path('CMakeLists.txt')
    for folder in ('cmake', 'src', 'resources', 'tests', 'tools/host', 'tools/reference'):
        yield from files(ROOT / folder)


def copy(src, dest):
    dest.parent.mkdir(parents=True, exist_ok=True)
    shutil.copy2(src, dest)


def inspect(build):
    stage = build / 'scan'
    bundle = stage / BUNDLE
    paths = {p.relative_to(bundle).as_posix() for p in bundle.rglob('*') if p.is_file()}
    if paths != {'Contents/Info.plist', 'Contents/MacOS/Lattice', 'Contents/_CodeSignature/CodeResources'}:
        raise ValueError(paths)
    info = plistlib.loads((bundle / 'Contents/Info.plist').read_bytes())
    if info['CFBundleIdentifier'] != 'audio.lattice.instrument' or info['CFBundlePackageType'] != 'BNDL':
        raise ValueError(info)
    subprocess.run(['codesign', '--verify', '--strict', bundle], check=True)
    deps = subprocess.check_output(['otool', '-L', stage / EXE], text=True)
    if any(not line.strip().startswith(('/System/Library/', '/usr/lib/')) for line in deps.splitlines()[1:]):
        raise ValueError(deps)
    return deps


def notices(dest):
    verify(ROOT / 'LICENSE', '3972dc9744f6499f0f9b2dbf76696f2ae7ad8af9b23dde66d6af86c9dfb36986')
    text = (ROOT / 'THIRD_PARTY_NOTICES.md').read_text(encoding='utf-8')
    for token in ('Grids', 'avrlib', 'VST3 SDK', 'VSTGUI', 'JSON for Modern C++', 'dr_wav',
                  'dr_mp3', 'dr_flac', 'miniaudio', 'MIT-0', 'GPL-3.0-or-later', 'BSD-3-Clause', 'MIT'):
        if token not in text:
            raise ValueError('Missing notice for ' + token)
    for name, entry in LOCK['files'].items():
        verify(CACHE / name, entry['sha256'])
    for name in ('LICENSE', 'THIRD_PARTY_NOTICES.md', 'cmake/inputs.json', 'tools/REBUILD.md'):
        copy(ROOT / name, dest / name)
    texts = ['sdk/LICENSE.txt', 'json/LICENSE.MIT']
    for key in LOCK['sdk']['modules']:
        if key != 'tutorials':
            texts.append(f'sdk/{key}/' + ('LICENSE' if key == 'vstgui4' else 'LICENSE.txt'))
    for name in texts:
        copy(CACHE / name, dest / 'licenses' / name)
    for name in LOCK['files']:
        if name.startswith('audio/'):
            header = CACHE / name
            marker = 'This software is available as a choice of the following licenses.'
            text = header.read_text(encoding='utf-8')
            notice = text[text.rindex(marker):]
            if 'MIT No Attribution' not in notice:
                raise ValueError(name)
            path = dest / 'licenses' / Path(name).with_suffix('.txt')
            path.parent.mkdir(parents=True, exist_ok=True)
            path.write_text(notice, encoding='utf-8')


def archive(root, dest):
    with tarfile.open(dest, 'w:gz', compresslevel=3) as tar:
        for path in sorted(root.iterdir()):
            tar.add(path, arcname=path.name)


def package(build, revision):
    prepare.sdk()
    subprocess.run([sys.executable, ROOT / 'tools/reference/compile_bank.py', '--check'], check=True)
    config = (build / 'CMakeCache.txt').read_text().splitlines()
    expected = {'CMAKE_BUILD_TYPE:STRING=Release', 'CMAKE_GENERATOR:INTERNAL=Unix Makefiles',
                f'CMAKE_HOME_DIRECTORY:INTERNAL={ROOT}', 'LATTICE_BUILD_VST3:BOOL=ON'}
    if not expected.issubset(config) or not build.is_relative_to(ROOT / 'build'):
        raise ValueError('Use a separate local Makefiles Release build with the VST3 enabled')
    output = ROOT / 'dist' / revision[:16]
    output.parent.mkdir(exist_ok=True)
    if output.exists():
        raise FileExistsError(output)
    with tempfile.TemporaryDirectory(dir=output.parent) as tmp:
        base = Path(tmp)
        src, binary, pair = base / 'source', base / 'mac', base / 'pair'
        pair.mkdir()
        for folder in (src, binary):
            notices(folder)
            (folder / 'REVISION').write_text(revision + '\n')
        for path in [*sources(), *ROOT.glob('tools/*.py'), Path('README.md'), Path('.gitattributes')]:
            if path.is_absolute():
                path = path.relative_to(ROOT)
            copy(ROOT / path, src / path)
        for path in [*files(CACHE / 'sdk'), *(Path('.cache') / key for key in LOCK['files'])]:
            copy(ROOT / path, src / path)
        subprocess.run([sys.executable, src / 'tools/reference/extract.py'], check=True)
        if fingerprint(src, sources()) != revision:
            raise ValueError('Inputs changed during packaging')
        records = src / 'records'
        records.mkdir()
        for cmd in (['clang', '--version'], ['cmake', '--version'], ['sw_vers']):
            (records / (cmd[0] + '.txt')).write_bytes(subprocess.check_output(cmd))
        log = records / 'build.log'
        with log.open('w') as stream:
            subprocess.run(['cmake', '--build', build, '--target', 'Lattice', '--clean-first',
                            '--verbose', '-j10'], stdout=stream, stderr=subprocess.STDOUT, check=True)
        (records / 'module.txt').write_text(inspect(build))
        shutil.copytree(build / 'scan' / BUNDLE, binary / BUNDLE)
        if fingerprint(ROOT, sources()) != revision:
            raise ValueError('Source changed during build')
        material = [p.relative_to(src) for p in src.rglob('*') if p.is_file()]
        (src / 'INPUTS.sha256').write_text(sums(src, material))
        archive(src, pair / 'source.tar.gz')
        archive(binary, pair / 'mac.tar.gz')
        checksums(pair)
        verify_pair(pair)
        pair.rename(output)
    print(output)


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--revision', action='store_true')
    parser.add_argument('--build', type=Path)
    args = parser.parse_args()
    revision = fingerprint(ROOT, sources())
    if args.revision:
        print(revision)
    elif args.build:
        package(args.build.resolve(), revision)
    else:
        parser.error('Use --revision or --build DIR')
