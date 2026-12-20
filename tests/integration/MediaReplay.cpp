#include "ModuleHost.h"
#include "media/SampleRef.h"
#include "public.sdk/source/common/memorystream.h"
#include "state/Project.h"
#include <cmath>
using namespace host;
using namespace lattice;
namespace {
std::string state;

void render(IComponent& component, IAudioProcessor& proc, bool audition) {
    ProcessSetup setup{kRealtime, kSample32, 64, 48000};
    CHECK(proc.setupProcessing(setup) == kResultOk);
    MemoryStream input(state.data(), state.size());
    CHECK(component.setState(&input) == kResultOk);
    CHECK(component.setActive(true) == kResultOk && proc.setProcessing(true) == kResultOk);
    if (audition) {
        HostMessage message;
        message.setMessageID("lattice.rack");
        auto a = message.getAttributes();
        a->setInt("version", 1);
        a->setInt("generation", 2);
        a->setInt("request", 1);
        a->setInt("slot", 0);
        a->setInt("action", 2);
        CHECK(FUnknownPtr<IConnectionPoint>(&component)->notify(&message) == kResultOk);
    }
    Block block;
    float peak[2]{};
    for (int i = 0; i < 48; ++i) {
        auto time = timeline::at({}, 64 * i);
        time.playing = !audition;
        block.context(time);
        CHECK(proc.process(block.data) == kResultOk);
        if (audition)
            CHECK(block.events.getEventCount() == 0);
        for (int ch = 0; ch < 2; ++ch)
            for (int j = 0; j < 64; ++j)
                peak[ch] = std::max(peak[ch], std::abs(block.floats[ch][j]));
    }
    CHECK(peak[0] > .001 && peak[1] > .001);
    MemoryStream saved;
    CHECK(component.getState(&saved) == kResultOk);
    std::string bytes(saved.getData(), saved.getSize());
    CHECK(bytes == state);
    state = bytes;
    CHECK(proc.setProcessing(false) == kResultOk && component.setActive(false) == kResultOk);
}
} // namespace

void test() {
    for (int channels : {1, 2})
        for (auto name : {"int.wav", "float.wav", "tone.flac", "vbr.mp3", "tone.aac", "tone.m4a"}) {
            Project p;
            p.value.output = Output::both;
            auto audio =
                decode(std::filesystem::path(FIXTURES) / (std::to_string(channels) + "-" + name));
            CHECK(audio.sample);
            p.samples[0] = audio.ref;
            state = encode(p);
            visit([](IComponent& c, IAudioProcessor& proc, IEditController&) { render(c, proc, true); });
            visit(
                [](IComponent& c, IAudioProcessor& proc, IEditController&) { render(c, proc, false); });
        }
}
