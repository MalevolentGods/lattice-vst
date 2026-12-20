#include "ModuleHost.h"
#include "public.sdk/source/common/memorystream.h"
#include "state/Project.h"
#include <set>
using namespace host;
using namespace lattice;
void test() {
    visit([](IComponent& component, IAudioProcessor& processor, IEditController&) {
        Project p;
        p.value.output = Output::both;
        auto& rhythm = p.value.pattern;
        rhythm.mode = Mode::euclidean;
        rhythm.euclidean.length.fill(1);
        rhythm.euclidean.density.fill(1.);
        for (auto& f : p.samples)
            f = decode(std::filesystem::path(FIXTURES) / "1-int.wav").ref;
        auto bytes = encode(p);
        MemoryStream stream(bytes.data(), bytes.size());
        CHECK(component.setState(&stream) == kResultOk);
        ProcessSetup setup{kRealtime, kSample32, 257, 48000};
        CHECK(processor.setupProcessing(setup) == kResultOk && component.setActive(true) == kResultOk &&
              processor.setProcessing(true) == kResultOk);
        Block b;
        auto render = [&](int pos, int n, IEventList* list) {
            b.context(timeline::at({}, pos));
            b.data.numSamples = n;
            b.data.outputEvents = list;
            CHECK(processor.process(b.data) == kResultOk);
        };
        render(-5, 64, &b.events);
        CHECK(b.events.getEventCount() == 6);
        std::set<int> ids;
        for (int i = 0; i < 6; ++i) {
            auto& evt = *b.events.getEventByIndex(i);
            CHECK(evt.type == Event::kNoteOnEvent && evt.sampleOffset == 5 && evt.noteOn.channel == 9);
            CHECK(evt.noteOn.pitch == p.value.slots[i].send.note && evt.noteOn.velocity == 100 / 127.f);
            ids.insert(evt.noteOn.noteId);
        }
        CHECK(ids.size() == 6);
        for (int pos = 59; pos < 3000; pos += 128)
            render(pos, std::min(128, 3000 - pos), nullptr);
        EventList limited(2);
        render(3000, 64, &limited);
        CHECK(limited.getEventCount() == 2 && b.bus.silenceFlags == 0);
        for (int i = 0; i < 2; ++i)
            CHECK(ids.erase(limited.getEventByIndex(i)->noteOff.noteId) == 1);
        for (int pos = 3064; pos < 6001; pos += 128)
            render(pos, std::min(128, 6001 - pos), nullptr);
        render(6001, 64, &b.events);
        CHECK(b.events.getEventCount() == 4 && b.bus.silenceFlags == 0);
        for (int i = 0; i < 4; ++i) {
            auto& evt = *b.events.getEventByIndex(i);
            CHECK(evt.sampleOffset == 0 && evt.type == Event::kNoteOffEvent &&
                  ids.erase(evt.noteOff.noteId) == 1);
        }
        CHECK(ids.empty());
        EventList none(0);
        render(0, 64, &none);
        render(64, 64, &b.events);
        CHECK(!b.events.getEventCount());
        render(0, 64, &b.events);
        CHECK(b.events.getEventCount() == 6);
        for (int pos = 64; pos < 2998; pos += 128)
            render(pos, std::min(128, 2998 - pos), &b.events);
        render(2998, 16, &b.events);
        CHECK(b.events.getEventCount() == 6 && b.events.getEventByIndex(0)->sampleOffset == 2);
        render(0, 64, &b.events);
        render(0, 64, &b.events);
        CHECK(b.events.getEventCount() == 12);
        for (int i = 0; i < 12; ++i)
            CHECK(b.events.getEventByIndex(i)->type ==
                  (i < 6 ? Event::kNoteOffEvent : Event::kNoteOnEvent));
        b.context({0, 120, 48000, 0, false});
        CHECK(processor.process(b.data) == kResultOk && b.events.getEventCount() == 6);
        for (auto mode : {Output::audio, Output::both, Output::midi}) {
            for (bool onlyFive : {false, true}) {
                Project kit;
                kit.value.output = mode;
                if (!onlyFive)
                    kit.samples = p.samples;
                else
                    for (auto& slot : kit.value.slots)
                        slot.send.enabled = slot.id == 5;
                auto state = encode(kit);
                MemoryStream saved(state.data(), state.size());
                CHECK(component.setState(&saved) == kResultOk);
                int on = 0, off = 0;
                bool sound = false;
                for (int pos = 0; pos < 96000; pos += 64) {
                    render(pos, 64, &b.events);
                    sound |= b.bus.silenceFlags == 0;
                    for (int k = 0; k < b.events.getEventCount(); ++k) {
                        auto e = b.events.getEventByIndex(k);
                        if (e->type == Event::kNoteOnEvent) {
                            ++on;
                            CHECK(!onlyFive || e->noteOn.pitch == 39);
                        } else
                            ++off;
                    }
                }
                CHECK(on == off && on == (mode == Output::audio ? 0 : onlyFive ? 3 : 23));
                CHECK(sound == (!onlyFive && mode != Output::midi));
            }
        }
        processor.setProcessing(false);
        component.setActive(false);
    });
}
