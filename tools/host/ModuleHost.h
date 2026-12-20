#pragma once
#include "Test.h"
#include "fixtures/Timeline.h"
#include "pluginterfaces/vst/ivstaudioprocessor.h"
#include "pluginterfaces/vst/ivsteditcontroller.h"
#include "pluginterfaces/vst/ivstmessage.h"
#include "pluginterfaces/vst/ivstprocesscontext.h"
#include "public.sdk/source/vst/hosting/eventlist.h"
#include "public.sdk/source/vst/hosting/hostclasses.h"
#include "public.sdk/source/vst/hosting/parameterchanges.h"

namespace host {
using namespace Steinberg;
using namespace Steinberg::Vst;
using Visit = void (*)(IComponent&, IAudioProcessor&, IEditController&);
void visit(Visit check);
struct Block {
    double samples[2][257]{};
    float floats[2][257]{};
    float* single[2]{floats[0], floats[1]};
    double* wide[2]{samples[0], samples[1]};
    AudioBusBuffers bus{};
    ProcessContext time{};
    ProcessData data;
    EventList events{512};
    Block(int n = 64, int precision = kSample32, int mode = kRealtime) {
        bus.numChannels = 2;
        if (precision == kSample32)
            bus.channelBuffers32 = single;
        else
            bus.channelBuffers64 = wide;
        data.processMode = mode;
        data.symbolicSampleSize = precision;
        data.numSamples = n;
        data.numOutputs = 1;
        data.outputs = &bus;
        data.outputEvents = &events;
        data.processContext = &time;
        context({});
    }
    void context(lattice::Context c) {
        time.state = ProcessContext::kProjectTimeMusicValid | ProcessContext::kTempoValid;
        if (c.playing)
            time.state |= ProcessContext::kPlaying;
        if (c.loop)
            time.state |= ProcessContext::kCycleValid | ProcessContext::kCycleActive;
        time.sampleRate = c.rate;
        time.projectTimeSamples = c.sample;
        time.projectTimeMusic = c.q;
        time.tempo = c.tempo;
        time.cycleStartMusic = c.start;
        time.cycleEndMusic = c.end;
        events.clear();
    }
};
inline void request(IComponent& component, int request, int output, int target = 20) {
    FUnknownPtr<IConnectionPoint> connection(&component);
    HostMessage message;
    message.setMessageID("lattice.edit");
    auto a = message.getAttributes();
    a->setInt("version", 1);
    a->setInt("generation", 1);
    a->setInt("request", request);
    a->setInt("output", output);
    a->setInt("target", target);
    a->setInt("channel", 10);
    a->setInt("cc", 7);
    CHECK(connection && connection->notify(&message) == kResultOk);
}
} // namespace host

namespace host {
struct Receipt {
    int64 accepted{}, acceptedAt{}, switched{}, switchedAt{}, late{}, request{};
};
inline thread_local Receipt receipt;
} // namespace host
