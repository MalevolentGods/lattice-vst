"""Relink the tagged VST3 from packaged application objects and compatible FFmpeg archives."""
import argparse
from pathlib import Path
import shutil
import subprocess
import sys

CODECS = ('avformat', 'avcodec', 'swresample', 'avutil')


def relink(source, codecs, output):
    records = source / 'records/build'
    target = Path('CMakeFiles/Lattice.dir')
    build = source / 'build/full'
    windows = sys.platform == 'win32'
    if not windows and sys.platform != 'darwin':
        raise SystemExit('Use the native Mac or Windows toolchain for the matching release archive.')
    # Reuse only the bundle layout and metadata from a successful clean build.
    template = build / 'scan/Lattice.vst3'
    exe = Path('Contents/x86_64-win/Lattice.vst3' if windows else 'Contents/MacOS/Lattice')
    objects = sorted((records / target).rglob('*.obj' if windows else '*.o'))
    if not objects or not any(p.name.startswith('Processor.cpp.') for p in objects):
        raise FileNotFoundError('Missing packaged Lattice objects')
    libs = ['sdk', 'vstgui_support', 'lattice_support', 'sdk_common', 'pluginterfaces',
            'base', 'vstgui', 'vstgui_uidescription', 'lattice_engine', 'lattice_core']
    sdk = records / ('lib' if windows else 'lib/Release')
    inputs = list(objects)
    for name in libs:
        folder = records if name.startswith('lattice_') else sdk
        inputs.append(folder / (name + '.lib' if windows else 'lib' + name + '.a'))
    inputs.extend(codecs / (n + '.lib' if windows else 'lib' + n + '.a') for n in CODECS)
    if windows:
        # v0.1.3 omitted the version resource. CMake generates it from cmake/Lattice.rc.in.
        resource = target / 'Lattice.rc.res'
        inputs.append((records if (records / resource).is_file() else build) / resource)
    for item in inputs:
        if not item.is_file():
            raise FileNotFoundError(item)
    shutil.copytree(template, output, ignore=shutil.ignore_patterns('_CodeSignature', exe.name))
    binary = output / exe
    if windows:
        subprocess.run(['link.exe', '/NOLOGO', '/DLL', '/MACHINE:X64', '/INCREMENTAL:NO',
                        '/OUT:' + str(binary), '/IMPLIB:' + str(output.with_suffix('.lib')),
                        *inputs, 'bcrypt.lib', 'user32.lib', 'shell32.lib', 'ole32.lib', 'kernel32.lib',
                        'gdi32.lib', 'winspool.lib', 'oleaut32.lib', 'uuid.lib', 'comdlg32.lib',
                        'advapi32.lib'], check=True)
    else:
        frameworks = ('CoreFoundation', 'Cocoa', 'QuartzCore', 'Accelerate', 'OpenGL', 'Foundation')
        subprocess.run(['xcrun', 'clang++', '-arch', 'arm64', '-bundle', '-o', binary,
                        *inputs, '-lexpat', *[a for f in frameworks for a in ('-framework', f)]],
                       check=True)
        subprocess.run(['codesign', '--force', '--sign', '-', output], check=True)
        subprocess.run(['codesign', '--verify', '--strict', output], check=True)
    print(f'Linked {len(objects)} packaged objects into {binary}')


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('codec_lib', type=Path, help='Replacement FFmpeg library directory')
    parser.add_argument('--out', type=Path, default=Path('relinked/Lattice.vst3'))
    args = parser.parse_args()
    relink(Path.cwd(), args.codec_lib.resolve(), args.out.resolve())
