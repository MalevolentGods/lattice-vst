#include "core/Scheduler.h"
#include <cmath>
namespace lattice {
double boundary(Mode mode, int64_t index, double swing) {
    if (mode == Mode::euclidean)
        return index * .25;
    int sub = int((index % 4 + 4) % 4);
    double h = .5 + swing / 6;
    double fractions[]{0, h / 2, h, (1 + h) / 2};
    return (index - sub) * .125 + fractions[sub] * .5;
}

bool incoming(Tick& tick, const Pattern& p) {
    if (!tick.valid)
        return false;
    auto start =
        p.mode == Mode::map ? int64_t(std::floor(tick.q * 2)) * 4 : int64_t(std::floor(tick.q * 4));
    double swing = p.map.variation == Variation::swing ? p.map.amount : 0;
    double eps = tick.delta * 1e-7;
    for (int k = 0; k <= 4; ++k) {
        auto q = boundary(p.mode, start + k, swing);
        if (q > tick.q + eps)
            break;
        if (q >= tick.q - eps || (!tick.entry && q > tick.q - tick.delta + eps)) {
            tick.q = q;
            return true;
        }
    }
    return false;
}
Step Scheduler::next(Tick tick, const Pattern& p, bool bypass) {
    if (!tick.valid || bypass) {
        active = false;
        return {};
    }
    double eps = tick.delta * 1e-7;
    bool entry = !active || tick.entry || p.mode != mode;
    double amount = p.map.variation == Variation::swing ? p.map.amount : 0;
    if (entry) {
        mode = p.mode;
        // Start at the current eighth. Search no more than its four steps.
        pending =
            mode == Mode::map ? int64_t(std::floor(tick.q * 2)) * 4 : int64_t(std::floor(tick.q * 4));
        for (int k = 0; k < 4 && boundary(mode, pending, amount) < tick.q - eps; ++k)
            ++pending;
        due = boundary(mode, pending, amount);
    } else if (swing != amount && due > tick.q + eps) {
        double revised = boundary(mode, pending, amount);
        if (revised >= tick.q - eps)
            due = revised;
    }
    active = true;
    swing = amount;
    if (entry || tick.loopEntry || variation != p.map.variation ||
        (mode == Mode::map && pending % 32 == 0 && due <= tick.q + eps))
        latched = p.map.variation == Variation::randomness ? p.map.amount : 0;
    variation = p.map.variation;
    if (due > tick.q + eps)
        return {};
    Step step{true, pending, rhythm(p, pending, latched), due};
    due = boundary(mode, ++pending, swing);
    return step;
}
} // namespace lattice
