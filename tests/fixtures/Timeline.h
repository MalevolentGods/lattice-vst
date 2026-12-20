#pragma once
#include "core/Scheduler.h"
#include <array>
namespace timeline {
struct Span {
    lattice::Context context;
    int frames;
    int frame;
};
inline constexpr std::array<Span, 5> passage{
    {{{0}, 192000, 0},
     {{8, 90, 48000, 192000, true, true, 12, 16}, 384000, 192000},
     {{20.0625, 90, 48000, 642000}, 128000, 576000},
     {{24.0625, 90, 48000, 770000, false}, 64, 704000},
     {{24.0625, 90, 48000, 770000}, 256000, 704064}}};
inline lattice::Context at(lattice::Context c, int offset) {
    c.q += offset * c.tempo / (60 * c.rate);
    c.sample += offset;
    if (c.loop && c.q >= c.end) {
        c.q -= c.end - c.start;
        c.sample -= int((c.end - c.start) * 60 * c.rate / c.tempo);
    }
    return c;
}
} // namespace timeline
