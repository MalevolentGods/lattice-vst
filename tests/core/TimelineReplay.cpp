#include "Test.h"
#include "fixtures/Timeline.h"
#include <algorithm>
#include <cmath>
#include <iostream>
#include <limits>
#include <vector>
using namespace lattice;
struct Hit {
    int frame, slot;
    bool companion;
    bool operator==(const Hit&) const = default;
};
static std::vector<Hit> replay(int block, bool split, bool changes) {
    std::vector<Hit> hits;
    Transport t;
    Scheduler s;
    Pattern p;
    p.map.amount = 1;
    for (auto [ctx, length, base] : timeline::passage) {
        std::cout << base << " q=" << ctx.q << " frames=" << length << '\n';
        for (int j = 0; j < length;) {
            int n = std::min(block, length - j);
            if (split && j < 2999)
                n = std::min(n, 2999 - j);
            if (split && j == 2999)
                n = 1;
            auto c = timeline::at(ctx, j);
            c.meter = block == 64 ? 3 : 4;
            t.begin(c);
            for (int i = 0; i < n; ++i) {
                int f = base + j + i;
                if (f == 48000)
                    p.map.density[2] = 0;
                if (changes && f == 576000)
                    p.mode = Mode::euclidean;
                auto step = s.next(t.next(), p, changes && f >= 72000 && f < 96000);
                for (int b = 0; b < 6; ++b)
                    if (step.mask & (1 << b))
                        hits.push_back({f, b + 1, b >= 3});
            }
            j += n;
        }
    }
    return hits;
}
void test() {
    for (bool changes : {false, true}) {
        auto a = replay(64, false, changes);
        CHECK(!a.empty() && a.front().frame == 0);
        CHECK(a == replay(257, true, changes));
        CHECK(std::adjacent_find(a.begin(), a.end()) == a.end());
        for (auto hit : a) {
            CHECK(hit.frame < 704000 || hit.frame >= 704064);
            if (changes)
                CHECK(hit.frame < 72000 || hit.frame >= 96000);
        }
        std::vector<Hit> loop[2];
        for (auto hit : a)
            if (hit.frame >= 320000 && hit.frame < 576000) {
                int pass = (hit.frame - 320000) / 128000;
                hit.frame -= pass * 128000;
                loop[pass].push_back(hit);
            }
        CHECK(!loop[0].empty() && loop[0] == loop[1]);
    }
    Transport t;
    Scheduler s;
    Pattern p;
    for (auto c : {Context{0, 0}, Context{NAN}, Context{0, 120, 0}, Context{0, 1e10},
                   Context{0, 120, 48000, 0, true, true, 0, .000001}, Context{1e300}}) {
        t.begin(c);
        CHECK(!t.next().valid);
    }
    t.begin({-.125});
    CHECK(s.next(t.next(), p).index == -1);
    t.begin({.01});
    CHECK(!s.next(t.next(), p).due);
    t.begin({0, 120, 44100});
    CHECK(s.next(t.next(), p).due);
    for (int i = 1; i <= 2756; ++i)
        CHECK(!s.next(t.next(), p).due);
    t.begin({2757. / 22050, 120, 44100, 2757});
    CHECK(s.next(t.next(), p).index == 1);
}
