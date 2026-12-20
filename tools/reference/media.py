"""Regenerate original test tones with FFmpeg 7.1, or stage verified fixtures offline."""
import argparse
from pathlib import Path
import subprocess
import hashlib
import json
import shutil
import wave

BASE = Path(__file__).resolve().parents[2] / 'tests/fixtures/media'
manifest = BASE / 'manifest.json'
cases = {'int.wav': 'pcm_s16le', 'float.wav': 'pcm_f32le', 'tone.flac': 'flac',
         'vbr.mp3': 'libmp3lame'}
# Only the external fixture generator encodes these negative test cases.
unsupported = {'tone.aac': 'aac', 'tone.m4a': 'aac', 'alac.m4a': 'alac'}


def sha(file):
    return hashlib.sha256(file.read_bytes()).hexdigest()


def make(ffmpeg):
    files = {}
    for ch in (1, 2):
        for name, codec in {**cases, **unsupported, 'high.wav': 'pcm_f32le'}.items():
            path = BASE / (str(ch) + '-' + name)
            rate = 192000 if name == 'high.wav' else 48000
            command = [ffmpeg, '-v', 'error', '-y', '-f', 'lavfi', '-i',
                       f'sine=frequency=440:duration=0.25:sample_rate={rate}',
                       '-ac', str(ch), '-c:a', codec, '-bitexact']
            if name == 'vbr.mp3':
                command += ['-q:a', '4']
            subprocess.run([*command, path], check=True)
            files[path.name] = sha(path)
    manifest.write_text(json.dumps(files, indent=2) + '\n')


def stage(dest):
    dest.mkdir(exist_ok=True, parents=True)
    files = json.loads(manifest.read_text())
    for name, digest in files.items():
        if sha(BASE / name) != digest:
            raise ValueError(name)
        shutil.copyfile(BASE / name, dest / name)
    for filename, n, channels in [('limit.wav', 1440000, 1), ('long.wav', 1440001, 1),
                                  ('surround.wav', 128, 3), ('empty.wav', 0, 1)]:
        with wave.open(str(dest / filename), 'wb') as f:
            f.setparams((channels, 2, 48000, n, 'NONE', ''))
            f.writeframes(bytes(n * 2 * channels))
    (dest / 'broken.wav').write_bytes((BASE / '1-int.wav').read_bytes()[:121])
    # Unsupported formats must still fail when renamed to a supported extension.
    shutil.copyfile(BASE / '1-tone.aac', dest / 'aac-renamed.mp3')
    shutil.copyfile(BASE / '1-alac.m4a', dest / 'fake.wav')


if __name__ == '__main__':
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument('--generate', metavar='FFMPEG')
    ap.add_argument('--stage', type=Path)
    args = ap.parse_args()
    if args.generate:
        make(args.generate)
    if args.stage:
        stage(args.stage)
