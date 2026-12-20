#include "Test.h"
#include "editor/Layout.h"
#include "engine/Engine.h"
using namespace lattice;
void test() {
    Lights l;
    Activity a;
    l.update(a, true);
    a.paths.fill(3);
    a.starts[4]++;
    l.update(a, false);
    for (int i = 0; i < 6; ++i)
        CHECK(l.path[i] == 1 && l.onset[i] == double(i == 4));
    ++a.paths[3];
    l.update(a, false);
    CHECK(l.path[3] == 1 && l.path[1] < 1);
    l.update(a, true);
    ++a.starts[2];
    l.update(a, false);
    CHECK(l.path[2] == 0 && l.onset[2] == 1);
    for (int n : {3, 5, 7})
        for (int i = -12; i < 120; ++i)
            CHECK(cycle(i * .25, n) == (i % n + n) % n);
    Engine e;
    e.process({}, 3000, {}, {});
    auto count = e.activity.paths;
    Layout scale;
    CHECK(scale.resize(1.5, 1, [](int, int) { return true; }));
    e.pool.offer(1, SamplePool::clear);
    e.process({.125, 120, 48000, 3000}, 100, {}, {});
    CHECK(e.activity.q > .125 && e.activity.playing && e.activity.paths[0] == count[0]);
}
