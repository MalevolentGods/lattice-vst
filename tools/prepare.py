"""Prepare only inputs recorded in cmake/inputs.json. Python 3.11+."""
import argparse
import hashlib
import json
import os
from pathlib import Path
import re
import shlex
import shutil
import subprocess
import sys
import tarfile
import tempfile
import urllib.request

ROOT = Path(__file__).resolve().parents[1]
CACHE = ROOT / '.cache'
LOCK = json.loads((ROOT / 'cmake/inputs.json').read_text())
WINDOWS = sys.platform == 'win32'
ALLOWED = {
    'demuxer': 'wav,flac,mp3',
    'decoder': 'pcm_u8,pcm_s16le,pcm_s24le,pcm_s32le,pcm_f32le,pcm_f64le,flac,mp3float',
    'parser': 'mpegaudio,flac',
}
LIBS = ['avformat', 'avcodec', 'swresample', 'avutil']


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


def check_config(folder):
    config = (folder / 'config.h').read_text()
    components = (folder / 'config_components.h').read_text()
    if '#define FFMPEG_LICENSE "LGPL version 3 or later"' not in config:
        raise ValueError('Unexpected FFmpeg license')
    enabled = set(re.findall(r'^#define CONFIG_(\w+) 1$', config + components, re.M))
    forbidden = enabled & {'GPL', 'NONFREE', 'NETWORK', 'SHARED', 'AVDEVICE', 'AVFILTER',
                           'SWSCALE', 'FFMPEG', 'FFPROBE', 'FFPLAY'}
    forbidden.update(v for v in enabled if v.startswith('LIB'))
    actual = {v for v in enabled if v.endswith(('_DECODER', '_DEMUXER', '_PARSER', '_PROTOCOL',
                                                '_ENCODER', '_MUXER', '_FILTER', '_HWACCEL', '_BSF'))}
    expected = {f'{item}_{kind}'.upper() for kind, names in ALLOWED.items()
                for item in names.split(',')}
    if forbidden or actual != expected:
        raise ValueError(f'FFmpeg configuration differs: {forbidden}, {actual ^ expected}')


def link_probe(folder, prefix):
    includes = [f'#include <lib{name}/{name}.h>' for name in LIBS]
    calls = ['av_find_input_format("wav")', 'av_find_input_format("flac")',
             'av_find_input_format("mp3")', 'avcodec_find_decoder(AV_CODEC_ID_PCM_S16LE)',
             'avcodec_find_decoder(AV_CODEC_ID_FLAC)', 'avcodec_find_decoder(AV_CODEC_ID_MP3)',
             '!av_find_input_format("mov")', '!av_find_input_format("aac")',
             '!avcodec_find_decoder(AV_CODEC_ID_AAC)',
             'swresample_version()', 'avutil_version()']
    probe = folder / 'probe.c'
    probe.write_text('\n'.join(includes) + '\nint main(void){return !(' + ' && '.join(calls) + ');}\n')
    if WINDOWS:
        exe = folder / 'probe.exe'
        subprocess.run(['cl', '/nologo', '/MD', '/I' + str(prefix / 'include'), probe,
                        *[prefix / 'lib' / (n + '.lib') for n in LIBS],
                        'bcrypt.lib', 'user32.lib', '/Fe:probe.exe'], cwd=folder, check=True)
        listing = subprocess.check_output(['dumpbin', '/dependents', exe], text=True)
        deps = re.findall(r'^\s*(\S+\.dll)\s*$', listing.lower(), re.M)
        unexpected = [s for s in deps if not s.startswith('api-ms-win-') and s not in
                      {'kernel32.dll', 'bcrypt.dll', 'user32.dll', 'vcruntime140.dll', 'ucrtbase.dll'}]
    else:
        exe = folder / 'probe'
        subprocess.run(['clang', '-I', prefix / 'include', probe,
                        *[prefix / 'lib' / f'lib{n}.a' for n in LIBS], '-o', exe], check=True)
        listing = subprocess.check_output(['otool', '-L', exe], text=True)
        deps = [s.strip().split()[0] for s in listing.splitlines()[1:]]
        unexpected = [s for s in deps if not s.startswith('/usr/lib/')]
    if not deps or unexpected:
        raise ValueError(f'Unexpected codec dependencies: {listing}')
    subprocess.run([exe], check=True)
    (folder / 'dependencies.txt').write_text(listing)
    print(listing)


def codecs():
    archive = CACHE / 'ffmpeg-8.1.4.tar.xz'
    prefix = CACHE / 'codecs'
    flags = ['--disable-everything', '--disable-autodetect', '--disable-network',
             '--disable-programs', '--disable-doc', '--disable-debug', '--disable-shared',
             '--enable-static', '--enable-version3', '--disable-avdevice', '--disable-avfilter',
             '--disable-swscale', '--disable-iconv', '--disable-asm']
    flags += [f'--enable-{key}={names}' for key, names in ALLOWED.items()]
    flags += (['--toolchain=msvc', '--arch=x86_64', '--extra-cflags=-MD'] if WINDOWS else
              ['--cc=clang', '--enable-pic', '--extra-cflags=-fvisibility=hidden'])
    key = {'source': digest(archive), 'flags': flags}
    stamp = prefix / 'verified.json'
    if stamp.exists():
        saved = json.loads(stamp.read_text())
        if saved['build'] != key:
            raise ValueError('Codec inputs changed. Move .cache/codecs aside and rebuild.')
        if saved['files'] != inventory(prefix):
            raise ValueError('Codec output drift')
        check_config(prefix)
        print('Verified cached static codecs')
        return
    with tempfile.TemporaryDirectory(dir=CACHE) as tmp:
        with tarfile.open(archive) as src:
            src.extractall(tmp, **({'filter': 'data'} if hasattr(tarfile, 'data_filter') else {}))
        folder = Path(tmp) / 'ffmpeg-8.1.4'
        configure = shlex.join(['./configure', '--prefix=' + prefix.as_posix(), *flags])
        command = configure + ' && make -j8 && make install'
        if WINDOWS:
            # Keep the MSVC linker ahead of MSYS /usr/bin/link.
            command = 'export PATH="$(dirname "$(command -v cl)"):$PATH"; ' + command
        # CreateProcess searches System32 before PATH and can select the WSL launcher.
        bash = shutil.which('bash')
        if WINDOWS and os.environ.get('MSYS_ROOT'):
            bash = str(Path(os.environ['MSYS_ROOT']) / 'usr/bin/bash.exe')
        if not bash:
            raise FileNotFoundError('Install bash (MSYS2 on Windows) to build FFmpeg')
        subprocess.run([bash, '-c', command], cwd=folder, check=True)
        check_config(folder)
        link_probe(folder, prefix)
        for item in ['config.h', 'config_components.h', 'dependencies.txt', 'ffbuild/config.mak']:
            (prefix / Path(item).name).write_bytes((folder / item).read_bytes())
    stamp.write_text(json.dumps(dict(build=key, files=inventory(prefix)), indent=2))


def inventory(folder):
    return {p.relative_to(folder).as_posix(): digest(p) for p in folder.rglob('*')
            if p.is_file() and p.name != 'verified.json'}


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--locked', required=True, action='store_true')
    parser.parse_args()
    if sys.version_info < (3, 11):
        parser.error('Python 3.11 or later required')
    inputs()
    sdk()
    codecs()
