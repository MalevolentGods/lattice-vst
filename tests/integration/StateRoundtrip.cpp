#include "Test.h"
#include "media/SampleWorker.h"
#include "state/Project.h"
#include <fstream>
#include <future>
using namespace lattice;
static void codec() {
    Project p;
    std::ifstream fixture("fixtures/state/v1.project.json");
    std::string text;
    CHECK(std::getline(fixture, text));
    CHECK(encode(p) == text);
    p.value.pattern.seed = UINT64_MAX;
    p.value.pattern.map.x = .12345678901234567;
    p.samples[2] = SampleRef{"音.wav", "/tmp/音.wav", std::string(64, 'a')};
    p.value.assignments[0] = {11, 1, 7};
    p.value.output = Output::both;
    Project copy;
    CHECK(parse(encode(p), copy) && copy == p);
    for (auto bad :
         {text + "x", text.substr(1), "{\"kind\":1," + text.substr(1), "{\"bad\":0," + text.substr(1),
          std::string(2097153, ' ') + text, std::string("\xef\xbb\xbf") + text,
          std::string(text).replace(text.find("\"version\":1"), 11, "\"version\":2"),
          std::string(text).replace(text.find("\"note\":36"), 9, "\"note\":38")}) {
        CHECK(!parse(bad, copy) && copy == p);
    }
}

#include "ModuleHost.h"
#include "public.sdk/source/common/memorystream.h"
using namespace host;
struct ShortStream : MemoryStream {
    tresult PLUGIN_API read(void* buffer, int32 n, int32* got) override {
        return MemoryStream::read(buffer, std::min<int32>(7, n), got);
    }
    tresult PLUGIN_API write(void* buffer, int32 n, int32* put) override {
        return MemoryStream::write(buffer, std::min<int32>(11, n), put);
    }
    void rewind() { seek(0, 0, nullptr); }
};
struct PinnedStream : ShortStream {
    std::promise<void> entered, resume;
    bool first = true;
    tresult PLUGIN_API write(void* buffer, int32 n, int32* put) override {
        if (first) {
            first = false;
            entered.set_value();
            resume.get_future().wait();
        }
        return ShortStream::write(buffer, n, put);
    }
};
static void overlap(IComponent& component, IAudioProcessor& processor, Project p, bool live) {
    auto original = encode(p);
    PinnedStream older;
    auto entered = older.entered.get_future();
    auto result = std::async(std::launch::async, [&] { return component.getState(&older); });
    entered.wait();
    Block b;
    for (int i = 1; i <= 2; ++i) {
        p.value.pattern.seed = 500 + i;
        p.value.pattern.map.x = .25 * i;
        p.samples[0] =
            decode(std::filesystem::path(FIXTURES) / (i == 1 ? "2-int.wav" : "1-tone.flac")).ref;
        auto next = encode(p);
        MemoryStream stream(next.data(), next.size());
        CHECK(component.setState(&stream) == kResultOk);
        if (live)
            CHECK(processor.process(b.data) == kResultOk);
    }
    ShortStream newer;
    auto saved = std::async(std::launch::async, [&] { return component.getState(&newer); });
    older.resume.set_value();
    CHECK(result.get() == kResultOk && saved.get() == kResultOk);
    Project first, last;
    CHECK(parse({older.getData(), size_t(older.getSize())}, first) && encode(first) == original);
    CHECK(parse({newer.getData(), size_t(newer.getSize())}, last) && last == p);
}
static void roundtrip(IComponent& component, IAudioProcessor& processor, IEditController& controller) {
    Project p;
    p.samples[0] = decode(std::filesystem::path(FIXTURES) / "1-int.wav").ref;
    p.samples[1] = p.samples[0];
    p.samples[1]->path += ".missing";
    p.samples[2] = decode(std::filesystem::path(FIXTURES) / "broken.wav").ref;
    p.samples[3] = p.samples[0];
    p.samples[3]->sha256[0] = p.samples[3]->sha256[0] == 'a' ? 'b' : 'a';
    p.value.pattern.map.amount = .125;
    Engine e;
    SampleWorker worker(e);
    CHECK(worker.restore(p, false));
    auto state = worker.state();
    CHECK(state.slots[0].status == "Ready" && state.slots[1].status == "Missing" &&
          state.slots[2].status == "Error" && state.slots[3].status == "Changed" &&
          state.slots[4].status == "Empty");
    CHECK(encode(worker.project()) == encode(p));
    CHECK(!state.slots[3].proposed.sha256.empty());
    // Older projects keep their unsupported references without disrupting other slots.
    auto legacy = p;
    for (auto file : {"1-tone.m4a", "2-tone.aac"}) {
        legacy.samples[4] = decode(std::filesystem::path(FIXTURES) / file).ref;
        CHECK(worker.restore(legacy, false));
        CHECK(worker.state().slots[4].status == "Error" && worker.state().slots[0].status == "Ready");
        CHECK(encode(worker.project()) == encode(legacy));
    }
    auto foreign = p;
    foreign.samples[0]->path = R"(Z:\Unresolved\音.wav)";
    CHECK(worker.restore(foreign, false));
    CHECK(worker.state().slots[0].status == "Missing" && encode(worker.project()) == encode(foreign));
    auto bytes = encode(p);
    MemoryStream input(bytes.data(), bytes.size());
    CHECK(component.setState(&input) == kResultOk);
    ShortStream saved;
    CHECK(component.getState(&saved) == kResultOk);
    CHECK(std::string_view(saved.getData(), saved.getSize()) == bytes);
    saved.rewind();
    CHECK(controller.setComponentState(&saved) == kResultOk);
    CHECK(controller.getParamNormalized(14) == .125);
    bytes.pop_back();
    MemoryStream broken(bytes.data(), bytes.size());
    CHECK(component.setState(&broken) != kResultOk);
    ShortStream after;
    CHECK(component.getState(&after) == kResultOk);
    CHECK(std::string_view(after.getData(), after.getSize()) == encode(p));
    ProcessSetup setup{kRealtime, kSample32, 64, 48000};
    CHECK(processor.setupProcessing(setup) == kResultOk && component.setActive(true) == kResultOk);
    CHECK(processor.setProcessing(true) == kResultOk);
    Block b;
    CHECK(processor.process(b.data) == kResultOk && b.bus.silenceFlags == 0);
    CHECK(b.floats[0][12] != 0 && b.floats[1][12] == b.floats[0][12]);
    for (auto file :
         {"1-int.wav", "2-float.wav", "1-tone.flac", "2-tone.flac", "1-vbr.mp3", "2-vbr.mp3"}) {
        p.samples[0] = decode(std::filesystem::path(FIXTURES) / file).ref;
        auto replacement = encode(p);
        MemoryStream live(replacement.data(), replacement.size());
        CHECK(component.setState(&live) == kResultOk);
        b.context({});
        CHECK(processor.process(b.data) == kResultOk);
        double peak = 0;
        for (int k = 1; k < 40; ++k) {
            b.context(timeline::at({}, 64 * k));
            CHECK(processor.process(b.data) == kResultOk);
            for (int j = 0; j < 64; ++j)
                peak = std::max(peak, std::abs(double(b.floats[0][j])));
        }
        CHECK(peak > .001);
        ShortStream latest;
        CHECK(component.getState(&latest) == kResultOk);
        CHECK(std::string_view(latest.getData(), latest.getSize()) == replacement);
    }
    overlap(component, processor, p, true);
    CHECK(processor.setProcessing(false) == kResultOk && component.setActive(false) == kResultOk);
    auto initial = encode(p);
    MemoryStream stream(initial.data(), initial.size());
    CHECK(component.setState(&stream) == kResultOk);
    overlap(component, processor, p, false);
}
void test() {
    codec();
    visit(roundtrip);
}
