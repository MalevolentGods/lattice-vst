#include "ModuleHost.h"
#include "media/Snapshot.h"
#include "public.sdk/source/common/memorystream.h"
#include "state/Project.h"

using namespace host;
using namespace lattice;

static Project readKit(IComponent& component) {
    MemoryStream stream;
    CHECK(component.getState(&stream) == kResultOk);
    Project kit;
    CHECK(parse({stream.getData(), size_t(stream.getSize())}, kit));
    return kit;
}

void test() {
    visit([](IComponent& component, IAudioProcessor& processor, IEditController&) {
        auto kit = readKit(component);
        constexpr const char* names[] = {"Kick 01.wav", "Snare 02.wav", "Hat 03.wav",
                                         "Kick 04.wav", "Snare 05.wav", "Hat 06.wav"};
        for (int i = 0; i < 6; ++i) {
            const auto& ref = kit.samples[i];
            CHECK(ref && ref->name == names[i]);
            CHECK(ref->path.starts_with("lattice:kit/v1/"));
            auto original = decode(std::filesystem::path("../resources/samples") / names[i]);
            CHECK(original.sample && original.ref.sha256 == ref->sha256);
            auto embedded = decode(nativePath(ref->path));
            CHECK(embedded.sample && embedded.ref == *ref);
            CHECK(embedded.sample->rate == 44100 && embedded.sample->left == original.sample->left);
        }
        ProcessSetup setup{kRealtime, kSample32, 257, 48000};
        CHECK(processor.setupProcessing(setup) == kResultOk);
        auto play = [&](bool audible) {
            CHECK(component.setActive(true) == kResultOk && processor.setProcessing(true) == kResultOk);
            Block b(257);
            CHECK(processor.process(b.data) == kResultOk);
            CHECK((b.bus.silenceFlags == 0) == audible);
            CHECK(processor.setProcessing(false) == kResultOk &&
                  component.setActive(false) == kResultOk);
        };
        auto recall = [&](const Project& p) {
            auto bytes = encode(p);
            MemoryStream stream(bytes.data(), bytes.size());
            CHECK(component.setState(&stream) == kResultOk);
            CHECK(readKit(component) == p);
        };
        play(true);
        recall(Project{});
        play(false);
        recall(kit);
        play(true);
        kit.samples[0].reset();
        kit.samples[4] = decode(std::filesystem::path(FIXTURES) / "1-int.wav").ref;
        recall(kit);
    });
}
