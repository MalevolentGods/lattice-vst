"""Check the pushed release tag and archive the exact tested VST3 bundle."""
import argparse
from pathlib import Path
import os
import platform
import plistlib
import re
import shutil
import subprocess
import sys
import tarfile
import tempfile

import package
from prepare import ROOT, CACHE, LOCK, WINDOWS


def check_version(tag, cz, cmake):
    part = r'(?:0|[1-9][0-9]*)'
    if not re.fullmatch(rf'{part}\.{part}\.{part}', cz) or tag != 'v' + cz or cmake != cz:
        raise ValueError(f'Version mismatch or invalid release: tag={tag}, cz={cz}, CMake={cmake}')
    return cz


def version(tag):
    cz = subprocess.check_output(['cz', 'version', '--project'], text=True, cwd=ROOT).strip()
    project = (ROOT / 'CMakeLists.txt').read_text()
    cmake = re.search(r'project\(Lattice VERSION (\S+) ', project)[1]
    return check_version(tag, cz, cmake)


def stage_assets(tag, artifacts, dest):
    """Check both platform manifests before combining their files for GitHub."""
    files = []
    manifests = []
    for target, suffix in [('macos-arm64', '.tar.gz'), ('windows-x64', '.zip')]:
        base = f'Lattice-{tag}-{target}'
        folder = artifacts / base
        names = [base + suffix, base + '-source.tar.gz']
        manifest = package.sums(folder, names)
        if (folder / 'SHA256SUMS').read_text() != manifest:
            raise ValueError(f'Archive checksum mismatch for {base}')
        files.extend(folder / name for name in names)
        manifests.append(manifest)
    dest.mkdir(parents=True)
    for path in files:
        shutil.copyfile(path, dest / path.name)
    (dest / 'SHA256SUMS').write_text(''.join(manifests), newline='\n')


def add_build_records(tar, build):
    for file in build.rglob('*'):
        if file.suffix in {'.obj', '.o', '.lib', '.a', '.res'} or file.name in {
                'build.ninja', 'link.txt', 'flags.make', 'CMakeCache.txt', 'rules.ninja'}:
            tar.add(file, arcname=Path('records/build') / file.relative_to(build))


def archive(build, tag, expected):
    cache = (build / 'CMakeCache.txt').read_text()
    actual = re.search(r'^CMAKE_PROJECT_VERSION:[^=]+=(.*)$', cache, re.M)[1]
    check_version(tag, expected, actual)
    if 'CMAKE_BUILD_TYPE:STRING=Release' not in cache:
        raise ValueError('Release configuration required')
    bundle = build / 'scan/Lattice.vst3'
    if WINDOWS:
        exe = bundle / 'Contents/x86_64-win/Lattice.vst3'
        system = 'windows-x64'
        cmd = '(Get-Item -LiteralPath $env:LATTICE_EXE).VersionInfo | ForEach-Object { $_.CompanyName; $_.ProductVersion }'
        details = subprocess.check_output(['powershell', '-NoProfile', '-Command', cmd],
                                          env=dict(os.environ, LATTICE_EXE=str(exe)), text=True)
        if details.splitlines() != ['Malevolent Gods', expected]:
            raise ValueError(details)
    elif sys.platform == 'darwin':
        system = 'macos-' + platform.machine()
        package.inspect(build)
        info = plistlib.loads((bundle / 'Contents/Info.plist').read_bytes())
        if info['CFBundleVersion'] != expected or 'Malevolent Gods' not in info['CFBundleGetInfoString']:
            raise ValueError(info)
    else:
        raise ValueError('Unsupported platform')

    out = ROOT / 'dist/ci'
    out.mkdir(parents=True, exist_ok=True)
    name = f'Lattice-{tag}-{system}'
    with tempfile.TemporaryDirectory() as tmp:
        folder = Path(tmp)
        package.notices(folder)
        package.copy(ROOT / 'tools/CI-BUILD.md', folder / 'tools/REBUILD.md')
        (folder / 'REVISION').write_text(package.fingerprint(ROOT, package.sources()) + '\n')
        shutil.copytree(bundle, folder / bundle.name)
        binary = Path(shutil.make_archive(str(out / name), 'zip' if WINDOWS else 'gztar', folder))

    source = out / (name + '-source.tar.gz')
    with tarfile.open(source, 'w:gz', compresslevel=3) as tar:
        for path in [*package.sources(), *ROOT.glob('tools/*.py'), Path('tools/requirements-release.txt'),
                     Path('tools/CI-BUILD.md'), Path('tools/release-notes.md'), Path('LICENSE'),
                     Path('THIRD_PARTY_NOTICES.md'), Path('README.md'), Path('.cz.toml'),
                     Path('.github/workflows/release.yml'), *ROOT.glob('docs/screenshots/*.png'),
                     *ROOT.glob('specs/*/evidence/ffmpeg-*.md'), *package.files(CACHE / 'sdk'),
                     *(Path('.cache') / key for key in LOCK['files'])]:
            tar.add(ROOT / path, arcname=(ROOT / path).relative_to(ROOT))
        tar.add(CACHE / 'codecs', arcname='records/codecs')
        for log in ('prepare.log', 'build.log'):
            tar.add(build.parent / log, arcname='records/' + log)
        add_build_records(tar, build)
    (out / 'SHA256SUMS').write_text(package.sums(out, [binary.name, source.name]))


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('tag')
    mode = parser.add_mutually_exclusive_group()
    mode.add_argument('--archive', type=Path)
    mode.add_argument('--stage', nargs=2, type=Path, metavar=('ARTIFACTS', 'DEST'))
    args = parser.parse_args()
    release = version(args.tag)
    if args.archive:
        archive(args.archive.resolve(), args.tag, release)
    if args.stage:
        stage_assets(args.tag, *args.stage)
    print(release)
