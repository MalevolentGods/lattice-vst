"""Pair the local Mac Makefiles Release build and its complete rebuild inputs."""
import argparse
import hashlib
from pathlib import Path
import plistlib
import re
import shlex
import shutil
import subprocess
import sys
import tarfile
import tempfile

import prepare
from prepare import ROOT, CACHE, LOCK, digest, verify

PAIR = ('mac.tar.gz', 'source.tar.gz')
CODECS = {'lib' + name + '.a' for name in prepare.LIBS}
LIBS = {'liblattice_' + name + '.a' for name in ('core', 'engine', 'support')}
LIBS.update('lib/Release/lib' + name + '.a' for name in (
    'sdk', 'vstgui_support', 'sdk_common', 'pluginterfaces', 'base', 'vstgui',
    'vstgui_uidescription'))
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


def link_arg(arg, sdk):
    path = Path(arg)
    if path.parent == CACHE / 'codecs/lib' and path.name in CODECS:
        return 'codecs/' + path.name
    if arg == sdk + '/usr/lib/libexpat.tbd':
        return '-lexpat'
    if arg in LIBS or re.fullmatch(r'CMakeFiles/Lattice.dir/(src/(editor|vst3)/\w+\.cpp|'
                                    r'\.cache/sdk/public\.sdk/source/main/macmain\.cpp)\.o', arg):
        return arg
    if arg in ('-O3', '-DNDEBUG', '-bundle', '-Wl,-headerpad_max_install_names', '-framework',
               'CoreFoundation', 'Cocoa', 'QuartzCore', 'Accelerate', 'UniformTypeIdentifiers',
               'OpenGL', 'Foundation') or re.fullmatch(r'-mmacosx-version-min=[0-9.]+', arg):
        return arg
    raise ValueError('Unexpected link input ' + arg)


def copy(src, dest):
    dest.parent.mkdir(parents=True, exist_ok=True)
    shutil.copy2(src, dest)


def relink(build, dest):
    cmd = shlex.split((build / 'CMakeFiles/Lattice.dir/link.txt').read_text())
    sdk = cmd[cmd.index('-isysroot') + 1]
    out = cmd.index('-o')
    if cmd[out+1] != 'VST3/Release/' + str(EXE):
        raise ValueError('Expected Makefiles Release module')
    args = [link_arg(arg, sdk) for arg in cmd[1:out] + cmd[out+2:]
            if arg not in ('-isysroot', sdk)]
    expected = LIBS | {'codecs/' + name for name in CODECS}
    if {arg for arg in args if arg.endswith('.a')} != expected:
        raise ValueError('Incomplete static library list')
    for arg in args:
        if arg.endswith(('.a', '.o')):
            source = CACHE / 'codecs/lib' / Path(arg).name if arg.startswith('codecs/') else build / arg
            copy(source, dest / arg)
    copy(build / 'Lattice.plist', dest / BUNDLE / 'Contents/Info.plist')
    script = dest / 'relink.sh'
    script.write_text(f'''#!/bin/sh
set -eu
cd "$(dirname "$0")"
mkdir -p Lattice.vst3/Contents/MacOS
xcrun clang++ -isysroot "$(xcrun --sdk macosx --show-sdk-path)" -o {EXE} {shlex.join(args)}
codesign --force --sign - Lattice.vst3
codesign --verify --strict Lattice.vst3
''')
    with tempfile.TemporaryDirectory(dir=dest.parent) as tmp:
        shutil.copytree(dest, Path(tmp) / 'test')
        subprocess.run(['sh', Path(tmp) / 'test/relink.sh'], check=True)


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
    for name in ('LICENSE', 'THIRD_PARTY_NOTICES.md', 'cmake/inputs.json', 'tools/REBUILD.md'):
        copy(ROOT / name, dest / name)
    texts = ['sdk/LICENSE.txt', 'json/LICENSE.MIT']
    for key in LOCK['sdk']['modules']:
        if key != 'tutorials':
            texts.append(f'sdk/{key}/' + ('LICENSE' if key == 'vstgui4' else 'LICENSE.txt'))
    for name in texts:
        copy(CACHE / name, dest / 'licenses' / name)
    with tarfile.open(CACHE / 'ffmpeg-8.1.4.tar.xz') as src:
        folder = dest / 'licenses/ffmpeg'
        folder.mkdir()
        for name in ('LICENSE.md', 'COPYING.LGPLv3', 'COPYING.GPLv3'):
            (folder / name).write_bytes(src.extractfile('ffmpeg-8.1.4/' + name).read())


def archive(root, dest):
    with tarfile.open(dest, 'w:gz', compresslevel=3) as tar:
        for path in sorted(root.iterdir()):
            tar.add(path, arcname=path.name)


def package(build, codec_log, revision):
    verify(ROOT / 'LICENSE', '3972dc9744f6499f0f9b2dbf76696f2ae7ad8af9b23dde66d6af86c9dfb36986')
    text = (ROOT / 'THIRD_PARTY_NOTICES.md').read_text()
    for token in ('Grids', 'avrlib', 'VST3 SDK', 'VSTGUI', 'JSON for Modern C++', 'FFmpeg 8.1.4',
                  'AAC', 'LGPL', 'GPL-3.0-or-later', 'BSD-3-Clause', 'MIT'):
        if token not in text:
            raise ValueError('Missing notice for ' + token)
    for name, entry in LOCK['files'].items():
        verify(CACHE / name, entry['sha256'])
    prepare.sdk()
    prepare.codecs()
    subprocess.run([sys.executable, ROOT / 'tools/reference/compile_bank.py', '--check'], check=True)
    config = (build / 'CMakeCache.txt').read_text().splitlines()
    expected = {'CMAKE_BUILD_TYPE:STRING=Release', 'CMAKE_GENERATOR:INTERNAL=Unix Makefiles',
                f'CMAKE_HOME_DIRECTORY:INTERNAL={ROOT}', 'LATTICE_BUILD_VST3:BOOL=ON'}
    if not expected.issubset(config) or not build.is_relative_to(ROOT / 'build'):
        raise ValueError('Use a separate local Makefiles Release build with the VST3 enabled')
    if not codec_log.is_file() or 'INSTALL' not in codec_log.read_text():
        raise ValueError('Supply the original FFmpeg compilation log')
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
        copy(codec_log, records / 'ffmpeg.log')
        for name in ('verified.json', 'config.h', 'config_components.h', 'dependencies.txt', 'config.mak'):
            copy(CACHE / 'codecs' / name, records / name)
        for cmd in (['clang', '--version'], ['cmake', '--version'], ['sw_vers']):
            (records / (cmd[0] + '.txt')).write_bytes(subprocess.check_output(cmd))
        log = records / 'build.log'
        with log.open('w') as stream:
            subprocess.run(['cmake', '--build', build, '--target', 'Lattice', '--clean-first',
                            '--verbose', '-j10'], stdout=stream, stderr=subprocess.STDOUT, check=True)
        (records / 'module.txt').write_text(inspect(build))
        shutil.copytree(build / 'scan' / BUNDLE, binary / BUNDLE)
        relink(build, src / 'relink')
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
    parser.add_argument('--codec-log', type=Path)
    args = parser.parse_args()
    revision = fingerprint(ROOT, sources())
    if args.revision:
        print(revision)
    elif args.build and args.codec_log:
        package(args.build.resolve(), args.codec_log, revision)
    else:
        parser.error('Use --revision or --build DIR --codec-log FILE')
