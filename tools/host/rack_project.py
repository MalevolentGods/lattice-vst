"""Build a private OpenStudio 0.1.09 input fixture for testing loaded audio."""
import argparse
import hashlib
import math
import random
import subprocess
import json
from pathlib import Path
import struct

ROOT = Path(__file__).resolve().parents[2]
ALPHABET = '.ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+'


def memory_block(data):
    """JUCE MemoryBlock, packed low bits first."""
    bits = used = 0
    result = []
    for byte in data:
        bits |= byte << used
        used += 8
        while used >= 6:
            result.append(ALPHABET[bits & 63])
            used -= 6
            bits >>= 6
    if used:
        result.append(ALPHABET[bits])
    return f'{len(data)}.' + ''.join(result)


def percussion(encoder):
    """Make six distinct sounds for listening checks, outside the plug-in."""
    directory = ROOT / 'build/live/drums'
    directory.mkdir(parents=True, exist_ok=True)
    files = [('Kick.wav', 'pcm_s16le'), ('Snare.wav', 'pcm_f32le'),
             ('Closed hat.flac', 'flac'), ('Sub.mp3', 'libmp3lame'),
             ('Clap.wav', 'pcm_s16le'), ('Open hat.flac', 'flac')]
    for index, (name, codec) in enumerate(files):
        randomizer = random.Random(42 + index)
        prev = 0
        data = bytearray()
        for frame in range(24000):
            t = frame / 48000
            noise = randomizer.uniform(-1, 1)
            high = (noise - prev) / 2
            prev = noise
            if index in (0, 3):
                pitch = 59 if index == 0 else 43
                phase = pitch * t + (2 if index == 0 else 0.5) * (1 - math.exp(-50 * t))
                signal = math.sin(math.tau * phase) * math.exp(-10 * t)
            elif index == 1:
                signal = (noise + 0.6 * math.sin(math.tau * 190 * t)) * math.exp(-21 * t)
            elif index == 4:
                signal = high * sum(math.exp(-decay * (t - start))
                                    for start, decay in [(0, 130), (.011, 150), (.023, 22)]
                                    if t >= start)
            else:
                signal = high * math.exp((-67 if index == 2 else -13) * t)
            data.extend(struct.pack('<f', .38 * min(1, t * 4000, (0.5 - t) * 200) * signal))
        path = directory / name
        subprocess.run([encoder, '-v', 'error', '-n', '-f', 'f32le', '-ar', '48000', '-ac', '1',
                        '-i', 'pipe:0', '-c:a', codec, '-bitexact', path], input=data, check=True)
        yield path


def kit(encoder=None):
    project = json.loads((ROOT / 'tests/fixtures/state/v1.project.json').read_bytes())
    filenames = ['1-int.wav', '2-float.wav', '1-tone.flac',
                 '2-vbr.mp3', '2-tone.flac', '1-vbr.mp3']
    paths = percussion(encoder) if encoder else (ROOT / 'build/full/fixtures' / n for n in filenames)
    for slot, path in zip(project['performance']['slots'], paths, strict=True):
        slot['sample'] = dict(name=path.name, path=str(path),
                              sha256=hashlib.sha256(path.read_bytes()).hexdigest())
    state = memory_block(json.dumps(project, separators=(',', ':')).encode())
    xml = f'<VST3PluginState><IComponent>{state}</IComponent></VST3PluginState>'.encode()
    return memory_block(b'VC2!' + struct.pack('<I', len(xml)) + xml + b'\x00')


# An empty timeline stops immediately in this host. The clip has no triggers.
SPAN = dict(id='lattice-span', name='Transport only', startTime=0, duration=8,
            offset=0, color='#6fdfc6', events=[])


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--drums', metavar='FFMPEG', help='encode percussion instead of 440 Hz tones')
    args = parser.parse_args()
    bundle = ROOT / 'build/full/scan/Lattice.vst3'
    if not bundle.is_dir():
        raise FileNotFoundError(bundle)
    track = dict(id='lattice-kit', name='Lattice kit', color='#6fdfc6', type='instrument',
                 inputType='midi', volume=1, volumeDB=0, pan=0, muted=False, soloed=False,
                 armed=False, monitorEnabled=False, masterSendEnabled=True, clips=[], midiClips=[SPAN],
                 instrumentPlugin=str(bundle), instrumentState=kit(args.drums))
    project = dict(version='1.1.0', projectName='Lattice playback fixture', savedAt=0,
                   projectSampleRate=44100, projectBitDepth=24, processingPrecision='float32',
                   tempo=120, timeSignature=dict(numerator=4, denominator=4), metronomeEnabled=False,
                   projectRange=dict(start=0, end=8), masterVolume=1, masterPan=0, tracks=[track])
    output = ROOT / 'build/live' / ('drums.osproj' if args.drums else 'kit.osproj')
    output.parent.mkdir(parents=True, exist_ok=True)
    with output.open('x') as stream:
        json.dump(project, stream, indent=2)
    print(output)
