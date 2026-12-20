#include "Test.h"
#include "fixtures/Timeline.h"
#include <algorithm>
#include <vector>
using namespace lattice;

static auto offsets(int edit, double initial, double after) {
    Transport t;
    t.begin({});
    Scheduler s;
    Pattern p;
    p.map.variation = Variation::swing;
    p.map.amount = initial;
    std::vector<std::pair<int, int>> events;
    for (int i = 0; i <= 12000; ++i) {
        if (i == edit)
            p.map.amount = after;
        auto r = s.next(t.next(), p);
        if (r.due)
            events.emplace_back(i, r.mask);
    }
    return events;
}
static auto partial(int block, bool bypass) {
    Transport t;
    Scheduler s;
    Pattern p;
    std::vector<int> masks;
    for (int base = 0; base < 120000; base += block) {
        t.begin(timeline::at({0, 120, 48000, 0, true, true, 1, 3}, base));
        for (int k = base; k < std::min(base + block, 120000); ++k) {
            int frame = k < 72000 ? k : k - 48000;
            if (frame == 12000 || frame == 24000)
                p.map.amount = 1;
            if (frame == 48000)
                p.map.amount = 0;
            auto r = s.next(t.next(), p, bypass && frame >= 36000 && frame < 60000);
            if (frame >= 24000) {
                if (frame < 36000 || !bypass)
                    CHECK(s.latched == 1);
                if (bypass && frame >= 60000)
                    CHECK(s.latched == 0);
            }
            if (r.due)
                masks.push_back(r.mask);
        }
    }
    return masks;
}
void test() {
    auto straight = offsets(-1, 0, 0), swung = offsets(-1, 1, 1);
    CHECK(straight.size() == 5 && swung.size() == 5);
    int expected[] = {0, 4000, 8000, 10000, 12000};
    for (int i = 0; i < 5; ++i) {
        CHECK(straight[i].first == 3000 * i && swung[i].first == expected[i]);
        CHECK(straight[i].second == swung[i].second);
    }
    CHECK(offsets(3500, 1, 0)[1].first == 4000);
    CHECK(offsets(3000, 0, 1)[1].first == 3000);
    CHECK(offsets(2500, 0, 1)[1].first == 4000);
    for (bool b : {false, true}) {
        CHECK(partial(64, b) == partial(257, b));
        CHECK(partial(1, b) == partial(64, b));
    }
    Pattern p;
    for (int cycle = 0; cycle < 2; ++cycle) {
        std::array<int, 6> count{};
        for (int i = 0; i < 32; ++i) {
            int mask = rhythm(p, cycle * 32 + i, 1);
            for (int k = 0; k < 6; ++k)
                count[k] += (mask >> k) & 1;
        }
        CHECK(count == (cycle == 0 ? std::array{7, 7, 12, 4, 5, 6} : std::array{7, 7, 10, 4, 5, 4}));
    }
    p.mode = Mode::euclidean;
    p.euclidean.length = {3, 5, 7};
    CHECK((rhythm(p, 15) >> 3) == 3);
    p.mode = Mode::map;
    CHECK(p.euclidean.length[1] == 5 && p.map.x == .5);
}
