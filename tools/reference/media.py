"""Stage verified fixtures and generate boundary cases offline."""
import argparse
from pathlib import Path
import hashlib
import json
import shutil
import struct
import wave

BASE = Path(__file__).resolve().parents[2] / 'tests/fixtures/media'
manifest = BASE / 'manifest.json'


def sha(file):
    return hashlib.sha256(file.read_bytes()).hexdigest()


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
    for name in ('1-tone.flac', '1-vbr.mp3'):
        data = (BASE / name).read_bytes()
        (dest / ('short-' + name)).write_bytes(data[:len(data) // 2])
    data = bytearray((BASE / '1-float.wav').read_bytes())
    struct.pack_into('<f', data, data.index(b'data') + 8, float('nan'))
    (dest / 'nan.wav').write_bytes(data)
    with wave.open(str(dest / 'odd.wav'), 'wb') as f:
        f.setparams((2, 2, 176400, 44100, 'NONE', ''))
        f.writeframes(struct.pack('<hh', 16384, -8192) * 44100)
    # Unsupported formats must still fail when renamed to a supported extension.
    shutil.copyfile(BASE / '1-tone.aac', dest / 'aac-renamed.mp3')
    shutil.copyfile(BASE / '1-alac.m4a', dest / 'fake.wav')


if __name__ == '__main__':
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument('--stage', type=Path, required=True)
    args = ap.parse_args()
    stage(args.stage)
