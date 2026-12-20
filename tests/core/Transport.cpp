#include "Test.h"
#include "core/Scheduler.h"
#include <cmath>
using namespace lattice;
void test() {
    Transport t;
    t.begin({-.125});
    auto tick = t.next();
    CHECK(tick.valid && tick.entry && tick.q == -.125);
    t.begin({-.125 + 1. / 24000, 90, 48000, 1});
    CHECK(!t.next().entry);
    t.begin({0, 120, 48000, 0, true, true, 0, 2. / 24000});
    CHECK(t.next().entry);
    CHECK(!t.next().entry);
    tick = t.next();
    CHECK(tick.entry && std::abs(tick.q) < 1e-14);
    t.begin({1.999875, 120, 48000, 47997, true, true, 1, 2});
    for (int k = 0; k < 6; ++k)
        t.next();
    t.begin({1.000125, 120, 48000, 24003, true, true, 1, 2});
    CHECK(!t.next().entry);
    t.begin({0, 120, 48000, 0, false});
    CHECK(!t.next().valid);
    t.begin({0, 120, 48000, 0, true, true, 0, 0});
    CHECK(!t.next().valid);
}
