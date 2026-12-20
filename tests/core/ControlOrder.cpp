#include "core/ControlOrder.h"
#include "Test.h"
#include <cmath>
#include <vector>
using namespace lattice;
struct Input {
    int id;
    std::vector<Point> pts;
    Queue queue() {
        return {id, int(pts.size()), this, [](void* src, int i, Point& p) {
                    p = static_cast<Input*>(src)->pts.at(i);
                    return true;
                }};
    }
};

static void duplicate(int n, int id, int count, double last, double expected) {
    Performance p;
    p.assignments[0] = {20, 1, 7};
    Controls c;
    Input input{id, std::vector<Point>(count, {0, 1 - last})};
    input.pts.back().value = last;
    if (n > 1)
        input.pts.push_back({1, 0});
    auto q = input.queue();
    c.begin(p, {&q, 1}, n);
    c.apply(p, 0);
    CHECK(c.overflow == (count > 8));
    CHECK(p.pattern.map.density[0] == expected);
    if (n)
        CHECK((rhythm(p.pattern, 0) & 9) == (expected == 0 ? 0 : 9));
    if (n > 1) {
        c.apply(p, 1);
        CHECK(p.pattern.map.density[0] == 0);
    }
}
void test() {
    Performance p;
    p.assignments[0] = {20, 1, 7};
    p.assignments[1] = {22, 2, 3};
    Controls c;
    Input kick{1020, {{0, 1}}}, hat{1022, {{0, 1}}}, automation{22, {{0, 0}, {0, NAN}}};
    Queue queues[]{hat.queue(), automation.queue(), kick.queue()};
    c.begin(p, queues, 64);
    p.pattern = Pattern{};
    c.apply(p, 0);
    CHECK(p.pattern.map.density == std::array{1., .5, 0.});
    CHECK(c.invalid);
    for (int n : {0, 1, 64, 257})
        for (int id : {20, 1020}) {
            duplicate(n, id, 2, 1, 1);
            duplicate(n, id, 2, 0, 0);
            duplicate(n, id, 8, 0, 0);
            duplicate(n, id, 9, 0, .5);
        }
    Input curve{20, {{1, 0}, {1, 1}}};
    auto q = curve.queue();
    c.begin(p, {&q, 1}, 2);
    c.apply(p, 0);
    CHECK(p.pattern.map.density[0] == .75);
    c.apply(p, 1);
    CHECK(p.pattern.map.density[0] == 1);
    c.begin(p, {}, 64);
    c.apply(p, 0);
    CHECK(p.pattern.map.density[0] == 1);
    int reads = 0;
    Queue huge{20, INT32_MAX, &reads, [](void* data, int i, Point& pt) {
                   ++*static_cast<int*>(data);
                   pt = {i == INT32_MAX - 1 ? 1 : 0, 0};
                   return true;
               }};
    c.begin(p, {&huge, 1}, 64);
    c.apply(p, 0);
    CHECK(c.overflow && p.pattern.map.density[0] == 1);
    c.apply(p, 1);
    CHECK(p.pattern.map.density[0] == 0 && reads <= 42);
    Input late{1020, {{1, 1}}};
    q = late.queue();
    c.begin(p, {&q, 1}, 2);
    c.apply(p, 0);
    CHECK(p.pattern.map.density[0] == 0);
    c.apply(p, 1);
    CHECK(p.pattern.map.density[0] == 1);
}
