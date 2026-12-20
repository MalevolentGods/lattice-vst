#include "Test.h"
#include "engine/Engine.h"
#include <cmath>
#include <numeric>
using namespace lattice;
struct Capture {
    Stereo value{};
    int notes{};
    Audio audio{this, [](void* self, int, Stereo s) { static_cast<Capture*>(self)->value = s; }};
    Writer out{this, [](void* self, Note n) {
                   static_cast<Capture*>(self)->notes += n.on;
                   return true;
               }};
};
static auto tone(bool stereo = false) {
    auto sample = std::make_unique<Sample>();
    sample->rate = 48000;
    sample->left.assign(256, .25f);
    if (stereo)
        sample->right.assign(256, .5f);
    return sample;
}
static void matrix();
void test() {
    matrix();
    Engine e;
    e.prepare(48000);
    Performance p;
    for (auto& slot : p.slots)
        slot.sample = e.pool.store(tone(slot.id == 1));
    CHECK(e.coordinator.inactive(p));
    Capture c;
    e.process({}, 1, {}, c.out, c.audio);
    CHECK(c.value.left == .25 && c.value.right == .375);
    e.process({1. / 24000, 120, 48000, 1}, 95999, {}, c.out, c.audio);
    CHECK(e.activity.starts == std::array<uint64_t, 6>{4, 5, 6, 2, 3, 3});
    CHECK(e.activity.starts == e.activity.paths && c.notes == 0);
    p.pattern.map.density = {0., 1., 0.};
    p.output = Output::both;
    p.slots[1].mute = true;
    CHECK(e.coordinator.inactive(p));
    Context stopped{0, 120, 48000, 0, false};
    e.process(stopped, 1, {}, c.out, c.audio);
    auto before = e.activity;
    e.preview(1);
    e.process(stopped, 1, {}, c.out, c.audio);
    CHECK(c.value.left == .125 && c.notes == 0 && e.activity.starts[1] == before.starts[1] + 1);
    CHECK(e.activity.paths == before.paths && before.q == e.activity.q);
    e.process(stopped, 256, {}, c.out, c.audio);
    CHECK(c.value.left == 0);
    e.process({}, 96000, {}, c.out, c.audio);
    CHECK(e.activity.starts[1] == before.starts[1] + 1 && e.activity.paths[1] > before.paths[1]);
    CHECK(e.activity.paths[0] == before.paths[0] && e.activity.paths[2] == before.paths[2]);
    p.output = Output::audio;
    p.pattern.map.density = {1, 0, 0};
    p.slots[3].sample = 0;
    CHECK(e.coordinator.inactive(p));
    e.process({}, 1, {}, c.out, c.audio);
    CHECK(c.value.right == .25);
    p.slots[0].sample = e.pool.store(tone());
    CHECK(e.coordinator.submit(p, e.coordinator.current.generation, 1));
    e.process({1. / 24000, 120, 48000, 1}, 1, {}, c.out, c.audio);
    CHECK(c.value.right == .25);
    p.slots[0].sample = 0;
    CHECK(e.coordinator.submit(p, e.coordinator.current.generation, 2));
    e.process({2. / 24000, 120, 48000, 2}, 1, {}, c.out, c.audio);
    CHECK(c.value.right == 0);
    e.prepare(96000);
    e.preview(1);
    e.process(stopped, 400, {}, c.out, c.audio);
    CHECK(c.value.right > 0);
}
#include "engine/Routing.h"
#include "fixtures/Timeline.h"
static void matrix() {
    for (auto mode : {Output::audio, Output::midi, Output::both}) {
        Engine e;
        e.prepare(48000);
        auto p = Performance{};
        p.output = mode;
        for (auto& s : p.slots)
            s.sample = e.pool.store(tone());
        CHECK(e.coordinator.inactive(p));
        Capture c;
        e.process({}, 96000, {}, c.out, c.audio);
        CHECK(c.notes == (mode == Output::audio ? 0 : 23));
        auto sum = [](auto& v) { return std::accumulate(v.begin(), v.end(), 0); };
        CHECK(sum(e.activity.paths) == 23 && sum(e.activity.starts) == (mode == Output::midi ? 0 : 23));
        for (auto& s : p.slots) {
            s.mute = true;
            s.sample = 0;
            s.send.enabled = s.id == 5;
        }
        p.slots[4].sample = e.pool.store(nullptr);
        CHECK(e.coordinator.inactive(p));
        c.notes = 0;
        e.process({}, 96000, {}, c.out, c.audio);
        CHECK(c.notes == (mode == Output::audio ? 0 : 3));
    }
    Engine e;
    Performance p;
    p.output = Output::both;
    auto old = p;
    CHECK(!route(p, 0, p.slots[1].send) && p == old);
    CHECK(route(p, 0, {false, 10, 38, 64}));
    CHECK(!route(p, 0, {true, 10, 38, 64}));
    CHECK(route(p, 0, {true, 11, 38, 64}));
    CHECK(e.coordinator.inactive(p));
    std::vector<Note> events;
    Writer out{&events, [](void* ptr, Note n) {
                   static_cast<std::vector<Note>*>(ptr)->push_back(n);
                   return true;
               }};
    e.process({}, 1500, {}, out);
    CHECK(events.size() == 2 && events[0].velocity == 64);
    CHECK(route(p, 0, {true, 11, 38, 7}));
    CHECK(e.coordinator.submit(p, 2, 1, true));
    e.process({.0625, 60, 48000, 1500}, 3001, {}, out);
    CHECK(events.size() == 4 && events[2].offset == 3000 && !events[2].on);
    events.clear();
    e.process({}, 1, {}, out);
    CHECK(events[0].velocity == 7);
    CHECK(route(p, 0, {true, 12, 40, 80}));
    CHECK(e.coordinator.submit(p, 2, 2, true));
    e.process(timeline::at({}, 1), 1, {}, out);
    CHECK(events.size() == 3 && !events[2].on && events[2].channel == 11 && events[2].pitch == 38);
    p.slots[3].send.enabled = false;
    CHECK(e.coordinator.submit(p, 2, 3, true));
    e.process(timeline::at({}, 2), 1, {}, out);
    CHECK(events.size() == 4 && events[3].pitch == 35);
}
