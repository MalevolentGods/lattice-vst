#include "presets/FactoryBank.h"
#include "Test.h"
#include "engine/Engine.h"
#include <numeric>
#include <set>
using namespace lattice;
using Trace = std::vector<std::pair<int, int>>;
static Trace render(int index, bool loaded) {
    Engine e;
    e.prepare(48000);
    Performance p;
    p.pattern = factory[index].pattern;
    p.output = Output::both;
    if (loaded)
        for (auto& slot : p.slots) {
            auto s = std::make_unique<Sample>();
            s->rate = 48000;
            s->left = {1};
            slot.sample = e.pool.store(std::move(s));
        }
    CHECK(e.coordinator.inactive(p));
    Trace trace;
    Writer out{&trace, [](void* t, Note n) {
                   if (n.on)
                       static_cast<Trace*>(t)->emplace_back(n.offset, n.pitch);
                   return true;
               }};
    e.process({}, 768000, {}, out);
    if (loaded)
        CHECK(e.activity.paths == e.activity.starts);
    if (index == 5)
        for (int cycle = 0; cycle < 2; ++cycle) {
            std::array<int, 6> counts{};
            for (auto [frame, note] : trace)
                if (frame / 96000 == cycle)
                    for (auto& slot : p.slots)
                        if (slot.send.note == note)
                            counts[slot.id - 1]++;
            CHECK(counts == (cycle ? std::array{7, 7, 10, 4, 5, 4} : std::array{7, 7, 12, 4, 5, 6}));
        }
    if (index == 4)
        CHECK(std::ranges::any_of(trace, [](auto event) { return event.first % 12000 == 4000; }));
    return trace;
}
void test() {
    size_t totals[] = {184, 152, 376, 312, 272, 276, 323};
    std::set<Trace> seen;
    for (int i = 0; i < 7; ++i) {
        CHECK(!factory[i].name.empty() && !factory[i].description.empty());
        auto t = render(i, false);
        CHECK(t.size() == totals[i] && t == render(i, true) && seen.insert(t).second);
    }
}
