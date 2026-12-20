#include "Test.h"
#include "engine/Engine.h"
#include "fixtures/Timeline.h"
using namespace lattice;
static void ringing() {
    Engine e;
    e.prepare(48000);
    Performance p;
    p.pattern.mode = Mode::euclidean;
    p.pattern.euclidean.density.fill(1);
    p.output = Output::both;
    p.assignments[0] = {20, 2, 3};
    p.slots[0].level = .7;
    auto sample = std::make_unique<Sample>();
    sample->rate = 48000;
    sample->left.assign(8000, .5f);
    p.slots[0].sample = e.pool.store(std::move(sample));
    CHECK(e.coordinator.inactive(p));
    Origin v;
    v.baseline.map.density.fill(0);
    CHECK(e.select(v, 2, 1, 1));
    std::vector<Note> notes;
    double tail = 0;
    e.process({}, 4000, {},
              {&notes,
               [](void* x, Note n) {
                   static_cast<std::vector<Note>*>(x)->push_back(n);
                   return true;
               }},
              {&tail, [](void* x, int, Stereo v) { *static_cast<double*>(x) = v.left; }});
    auto& after = e.coordinator.current.value;
    CHECK(after.assignments == p.assignments && after.output == p.output && after.slots == p.slots);
    CHECK(tail > 0 && !notes.empty());
    for (auto n : notes)
        CHECK(n.offset == (n.on ? 0 : 3000));
    CHECK(std::count_if(notes.begin(), notes.end(), [](auto n) { return n.on; }) * 2 == notes.size());
}
void test() {
    ringing();
    for (int size : {1, 64, 257})
        for (bool swing : {false, true})
            for (int delay : {-1, 0, 1}) {
                Engine e;
                Origin v;
                v.baseline.seed = 88;
                v.baseline.map.density.fill(0);
                if (swing) {
                    v.baseline.map.variation = Variation::swing;
                    v.baseline.map.amount = 1;
                }
                uint64_t edge = swing ? 4000 : 3000, when = edge + delay;
                CHECK(e.select(v, 1, 1, when));
                for (int i = 0; i <= 9000; i += size)
                    e.process(timeline::at({}, i), size, {}, {});
                auto& s = e.coordinator.current;
                CHECK(s.acceptedAt == when && s.switchedAt == (delay > 0 ? edge * 2 : edge));
                CHECK(s.value.pattern.seed == 88 && !s.pendingPreset && !s.late);
            }
    Engine e;
    Origin v;
    v.baseline.seed = 94;
    e.process({}, 8, {}, {});
    CHECK(e.select(v, 1, 1, 2));
    e.process(timeline::at({}, 8), 1, {}, {});
    auto& s = e.coordinator.current;
    CHECK(s.late && s.acceptedAt == 8 && s.pendingPreset == 1);
    v.baseline.seed = 55;
    CHECK(e.select(v, 1, 2));
    e.process(timeline::at({}, 9), 3, {}, {});
    CHECK(s.pendingPreset == 2 && s.value.pattern.seed == 42);
    e.process({2, 120, 48000, 48000}, 1, {}, {});
    CHECK(s.switchedAt == 12 && s.value.pattern.seed == 55 && s.switched == 2);
    v.baseline.seed = 99;
    CHECK(e.select(v, 1, 3));
    e.process({2.01, 120, 48000, 48240}, 1, {}, {});
    e.process({0, 120, 48000, 0, false}, 0, {}, {});
    CHECK(s.switchedAt == 14 && s.value.pattern.seed == 99);
    v.baseline.seed = 98;
    CHECK(e.select(v, 1, 4));
    e.process({2.99, 120, 48000, 71760, true, true, 1, 3}, 241, {}, {});
    CHECK(s.switched == 4 && s.switchedAt == 254);
}
