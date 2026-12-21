"""Embed the six unmodified WAVs in rack order."""
from pathlib import Path
import sys


def generate(files):
    yield '#include "media/DefaultKit.h"'
    yield 'namespace lattice {'
    for index, path in enumerate(files):
        data = path.read_bytes()
        yield f'static constexpr uint8_t wav{index}[] = {{'
        for start in range(0, len(data), 24):
            yield ','.join(map(str, data[start:start + 24])) + ','
        yield '};'
    yield 'constinit const std::array<KitSample, 6> defaultKit{{'
    for index, path in enumerate(files):
        yield f'    {{"{path.name}", "lattice:kit/v1/{index + 1}", wav{index}}},'
    yield '}};'
    yield '} // namespace lattice'


if __name__ == '__main__':
    output, *samples = map(Path, sys.argv[1:])
    output.write_text('\n'.join(generate(samples)) + '\n', encoding='utf-8')
