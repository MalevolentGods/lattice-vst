#include "Test.h"
#include "engine/Engine.h"
#include <vector>
using namespace lattice;

void test() {
    Engine e;
    Performance p;
    p.output = Output::midi;
    CHECK(e.coordinator.inactive(p));
    std::vector<Note> notes;
    Writer out{&notes, [](void* data, Note n) {
                   static_cast<std::vector<Note>*>(data)->push_back(n);
                   return true;
               }};
    e.process({}, 1, {}, out);
    CHECK(!notes.empty());
    auto starts = notes;
    notes.clear();
    Context stopped;
    stopped.playing = false;
    e.process(stopped, 64, {}, {});
    CHECK(e.activity.backpressure);
    p.slots[0].send.note = 60;
    CHECK(e.coordinator.submit(p, 2, 1));
    e.process({}, 1, {}, out);
    CHECK(notes.size() == starts.size() * 2);
    for (size_t i = 0; i < starts.size(); ++i) {
        CHECK(!notes[i].on && notes[i].pitch == starts[i].pitch && notes[i].id == starts[i].id);
        CHECK(notes[i + starts.size()].on);
    }
    CHECK(notes[starts.size()].pitch == 60);
    notes.clear();
    e.process({1. / 24000, 120, 48000, 1}, 3000, {}, out);
    CHECK(notes.size() >= starts.size() && !notes.front().on && notes.front().offset == 2999);
    notes.clear();
    e.process({}, 0, {}, out);
    CHECK(notes.empty());
}
