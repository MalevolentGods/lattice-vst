#include "core/Scheduler.h"
#include <cmath>
#include <limits>

namespace lattice {
bool Transport::wrap() {
    if (!context.loop || position() < context.end - delta * 1e-7)
        return false;
    wrappedFrames += (context.end - context.start) / delta;
    anchor = context.start + std::max(0., position() - context.end);
    elapsed = 0;
    entry = true;
    crossed = false;
    return true;
}

void Transport::begin(Context c) {
    double step = c.tempo / 60 / c.rate;
    bool good = c.playing && std::isfinite(c.q) && std::abs(c.q) < 1e12 && std::isfinite(c.rate) &&
                c.rate > 0 && step > 0 && step <= 1. / 12 && c.q + step > c.q && c.sample < INT64_MAX;
    if (c.loop)
        good = good && std::isfinite(c.start) && std::isfinite(c.end) && std::abs(c.start) < 1e12 &&
               std::abs(c.end) < 1e12 && c.end - c.start >= step && c.q < c.end + step * 1e-7 &&
               c.start + step > c.start;
    if (!good) {
        running = false;
        return;
    }

    // A changed tempo starts a new slope without resetting the grid.
    // Hosts can report either a continuous sample counter or the wrapped
    // project position. The musical anchor must still agree in either case.
    bool sameSample = expectedSample == c.sample ||
                      (wrappedFrames > 0 &&
                       std::abs((double(expectedSample) - double(c.sample)) - wrappedFrames) <= .5);
    wrappedFrames = 0;
    bool contiguous = running && sameSample && std::abs(c.q - position()) <= delta * 1e-7;
    bool loopChanged = c.loop != context.loop || c.start != context.start || c.end != context.end;
    if (!contiguous || delta != step) {
        anchor = c.q;
        elapsed = 0;
    }
    context = c;
    expectedSample = c.sample;
    entry = !contiguous;
    if (entry || loopChanged)
        crossed = false;
    delta = step;
    running = true;
}

Tick Transport::next() {
    if (!running || expectedSample == INT64_MAX || elapsed == INT64_MAX)
        return {};
    wrap();
    double q = position();
    if (!std::isfinite(q) || std::abs(q) >= 1e12 || q + delta == q) {
        running = false;
        return {};
    }
    bool loopEntry = context.loop && !crossed && q >= context.start - delta * 1e-7;
    crossed |= loopEntry;
    Tick tick{true, entry, loopEntry, q, delta};
    entry = false;
    ++elapsed;
    ++expectedSample;
    return tick;
}
} // namespace lattice
