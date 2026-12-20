#include "Test.h"
#include "engine/Exchange.h"
#include <cmath>
#include <future>
#include <thread>
using namespace lattice;
void test() {
    Coordinator c;
    Performance p;
    CHECK(p.valid() && p.pattern.valid() && p.pattern.seed == 42);
    CHECK(p.pattern.map.density == std::array{.5, .5, .5});
    CHECK(p.pattern.euclidean.length == std::array{16, 16, 16});
    int notes[] = {36, 38, 42, 35, 39, 46};
    for (int i = 0; i < 6; ++i) {
        auto slot = p.slots[i];
        CHECK(slot.id == i + 1 && slot.level == .5 && !slot.sample && !slot.mute);
        CHECK(slot.send.enabled && slot.send.channel == 10 && slot.send.note == notes[i] &&
              slot.send.velocity == 100);
    }
    auto bad = p;
    bad.slots[0].send = bad.slots[1].send;
    CHECK(!c.inactive(bad));
    bad = p;
    bad.assignments[0] = {1, 1, 0};
    CHECK(!c.inactive(bad));
    bad = p;
    bad.pattern.map.y = NAN;
    CHECK(!c.submit(bad, c.current.generation, 1));
    CHECK(!c.submit(p, c.current.generation + 1, 1));
    CHECK(c.inactive(p));
    uint64_t gen = c.current.generation;
    CHECK(!c.submit(p, gen - 1, 1));
    for (int i = 0; i < 16; ++i)
        CHECK(c.submit(p, gen, i + 1));
    CHECK(!c.submit(p, gen, 17));
    c.consume();
    CHECK(c.current.ack == 16);
    std::future<Snapshot> reader;
    c.editor([&](const Snapshot& oldUI) {
        c.save([&](const Snapshot& old) {
            for (int i = 1; i <= 2; ++i) {
                p.slots[0].sample = i;
                p.pattern.seed = i;
                CHECK(c.submit(p, gen, 16 + i));
                c.consume();
                c.current.value.pattern.map.x = i * .25;
                c.commit();
            }
            CHECK(old.value.pattern.seed == 42 && oldUI.value.pattern.seed == 42);
            reader = std::async(std::launch::async, [&] {
                Snapshot result;
                c.save([&](auto& s) { result = s; });
                return result;
            });
        });
    });
    auto result = reader.get();
    CHECK(result.ack == 18 && result.value.pattern.seed == 2);
    CHECK(result.value.slots[0].sample == 2 && result.value.pattern.map.x == .5);
    p.pattern.seed = 99;
    CHECK(c.inactive(p));
    c.save([](const Snapshot& s) { CHECK(s.value.pattern.seed == 99); });
}
