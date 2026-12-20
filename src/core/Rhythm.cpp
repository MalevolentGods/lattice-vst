// Grids adaptation, copyright 2011 Emilie Gillet. AVR arithmetic 2009 Emilie Gillet.
// SPDX-License-Identifier: GPL-3.0-or-later
// Adapted for song-relative steps and indexed variation on 2026-12-19.
#include "core/Pattern.h"
#include "grids/Tables.h"

namespace lattice {
int byteValue(double value) {
    return int(value * 255 + .5);
}

static int mix(int a, int b, int w) {
    return ((255 - w) * a + w * b) >> 8;
}

int strength(const Map& map, int part, int step) {
    int x = byteValue(map.x), y = byteValue(map.y);
    int cell = 5 * (x / 64) + y / 64;
    int offset = part * 32 + step;
    auto alongX = [&](int index) {
        return mix(grids::nodes[index][offset], grids::nodes[index + 5][offset], 4 * (x % 64));
    };
    return mix(alongX(cell), alongX(cell + 1), 4 * (y % 64));
}

static uint64_t splitMix(uint64_t index) {
    auto z = index + 0x9e3779b97f4a7c15ULL;
    z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9ULL;
    z = (z ^ (z >> 27)) * 0x94d049bb133111ebULL;
    return z ^ (z >> 31);
}

int rhythm(const Pattern& p, int64_t step, double latched) {
    int mask = 0;
    for (auto part : parts) {
        int i = part.index;
        bool main, companion;
        if (p.mode == Mode::map) {
            int j = int((step % 32 + 32) % 32);
            auto cycle = uint64_t((step - j) / 32);
            int level = strength(p.map, i, j);
            if (p.map.variation == Variation::randomness) {
                auto r = int(splitMix(p.seed + 3 * cycle + i) >> 56);
                level = std::min(255, level + (r * (byteValue(latched) / 4)) / 256);
            }
            main = level > 255 - byteValue(p.map.density[i]);
            companion = main && level > 192;
        } else {
            int length = p.euclidean.length[i];
            int bit = int((step % length + length) % length);
            int index = (length - 1) * 32 + byteValue(p.euclidean.density[i]) / 8;
            main = (grids::masks[index] >> bit) & 1;
            companion = bit == 0;
        }
        if (main)
            mask |= 1 << (part.main() - 1);
        if (companion)
            mask |= 1 << (part.companion() - 1);
    }
    return mask;
}
} // namespace lattice
