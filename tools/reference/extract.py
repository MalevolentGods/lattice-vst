"""Extract production tables in x-major map order. Never used by the oracle."""
import hashlib
import json
from pathlib import Path
import re

root = Path(__file__).resolve().parents[2]
files = json.loads((root / 'cmake/inputs.json').read_text())['files']


def read(name):
    data = (root / '.cache' / name).read_bytes()
    if hashlib.sha256(data).hexdigest() != files[name]['sha256']:
        raise ValueError(name)
    return data.decode()


data = read('grids/resources.cc')
generator = read('grids/pattern_generator.cc')
order = re.findall(r'node_\d+', generator.split('drum_map[5][5] = {')[1].split('};')[0])
if len(order) != 25 or len(set(order)) != 25:
    raise ValueError('Wrong map shape')


def table(name, size):
    values = re.findall(r'\d+', data.split(name + '[] PROGMEM = {')[1].split('};')[0])
    if len(values) != size:
        raise ValueError(name)
    return ',\n'.join('    ' + ', '.join(values[i:i+8]) for i in range(0, size, 8))


text = """// Copyright 2011, 2012 Emilie Gillet.
// SPDX-License-Identifier: GPL-3.0-or-later
// Ordered and converted for Lattice on 2026-12-19 by tools/reference/extract.py.
#pragma once
#include <cstdint>
namespace lattice::grids {
inline constexpr uint8_t nodes[25][96] = {
"""
for node in order:
    text += '  { // ' + node + '\n' + table(node, 96) + '\n  },\n'
text += '};\ninline constexpr uint32_t masks[1024] = {\n'
text += table('lut_res_euclidean', 1024) + '\n};\n}\n'
(root / 'resources/grids/Tables.h').write_text(text, newline='\n')
