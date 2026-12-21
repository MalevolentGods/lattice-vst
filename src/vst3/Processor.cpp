#include "media/DefaultKit.h"
#include "pluginterfaces/vst/ivstevents.h"
#include "pluginterfaces/vst/ivstprocesscontext.h"
#include "vst3/Plugin.h"
#include <cmath>
namespace lattice::plugin {
Processor::Processor() {
    setControllerClass(uid(controllerId));
    processContextRequirements.needTransportState()
        .needProjectTimeMusic()
        .needTempo()
        .needCycleMusic()
        .needContinousTimeSamples();
}
tresult PLUGIN_API Processor::initialize(FUnknown* host) {
    auto result = AudioEffect::initialize(host);
    if (result != kResultOk)
        return result;
    // Publish the kit before the first getState, without starting a new project generation.
    try {
        for (int i = 0; i < 6; ++i)
            if (!worker.drop(i, {std::string(defaultKit[i].path)}))
                return kResultFalse;
        worker.wait();
        engine.process({.playing = false}, 0, {}, {});
        for (const auto& slot : engine.coordinator.current.value.slots)
            if (!slot.sample)
                return kResultFalse;
    } catch (...) {
        return kResultFalse;
    }
    addAudioOutput(STR16("Stereo"), SpeakerArr::kStereo);
    addEventInput(STR16("Controllers"), 16);
    addEventOutput(STR16("Drums"), 16);
    return kResultOk;
}
tresult PLUGIN_API Processor::setBusArrangements(SpeakerArrangement*, int32 n, SpeakerArrangement* out,
                                                 int32 m) {
    return !n && m == 1 && out && *out == SpeakerArr::kStereo ? kResultOk : kResultFalse;
}
tresult PLUGIN_API Processor::canProcessSampleSize(int32 size) {
    return size == kSample32 || size == kSample64 ? kResultOk : kResultFalse;
}
tresult PLUGIN_API Processor::setupProcessing(ProcessSetup& setup) {
    if (!std::isfinite(setup.sampleRate) || setup.sampleRate <= 0 || setup.maxSamplesPerBlock < 1 ||
        canProcessSampleSize(setup.symbolicSampleSize) != kResultOk)
        return kInvalidArgument;
    engine.prepare(setup.sampleRate);
    return AudioEffect::setupProcessing(setup);
}
tresult PLUGIN_API Processor::setProcessing(TBool state) {
    if (!state)
        engine.interrupt();
    return kResultOk;
}
static Context musical(ProcessContext* time, double rate) {
    Context c{};
    c.rate = rate;
    c.playing = time && (time->state & ProcessContext::kPlaying);
    if (!time)
        return c;
    c.q = time->projectTimeMusic;
    c.sample = time->projectTimeSamples;
    c.loop = time->state & ProcessContext::kCycleActive;
    if (c.loop) {
        c.start = time->cycleStartMusic;
        c.end = time->cycleEndMusic;
    }
    unsigned required = ProcessContext::kProjectTimeMusicValid | ProcessContext::kTempoValid;
    if (c.loop)
        required |= ProcessContext::kCycleValid;
    c.tempo = (time->state & required) == required ? time->tempo : 0;
    return c;
}
template <class T> static bool clear(T** channels, int frames, int slice) {
    if (!channels)
        return false;
    for (int i = 0; i < 2; ++i)
        if (channels[i]) {
            for (int offset = 0; offset < frames;) {
                int count = std::min(slice, frames - offset);
                std::fill_n(channels[i] + offset, count, T{});
                offset += count;
            }
        }
    return channels[0] && channels[1];
}
template <class T> static void mix(void* ptr, int frame, Stereo value) {
    auto& bus = *static_cast<AudioBusBuffers*>(ptr);
    T** channels;
    if constexpr (std::is_same_v<T, float>)
        channels = bus.channelBuffers32;
    else
        channels = bus.channelBuffers64;
    channels[0][frame] = T(value.left);
    channels[1][frame] = T(value.right);
    if (value.left != 0)
        bus.silenceFlags &= ~uint64_t(1);
    if (value.right != 0)
        bus.silenceFlags &= ~uint64_t(2);
}
tresult PLUGIN_API Processor::process(ProcessData& data) {
    auto count = data.numSamples;
    bool valid = count >= 0 && processSetup.maxSamplesPerBlock > 0;
    if (count > 0) {
        valid = valid && data.numOutputs == 1 && data.outputs && data.outputs[0].numChannels == 2 &&
                data.symbolicSampleSize == processSetup.symbolicSampleSize;
        if (valid) {
            auto& bus = data.outputs[0];
            valid = data.symbolicSampleSize == kSample32
                        ? clear(bus.channelBuffers32, count, processSetup.maxSamplesPerBlock)
                        : clear(bus.channelBuffers64, count, processSetup.maxSamplesPerBlock);
            bus.silenceFlags = 3;
        }
    }
    if (!valid) {
        engine.interrupt();
        if (count > 0)
            engine.process({0, 120, 48000, 0, false}, 1, {}, {data.outputEvents, send});
        return kInvalidArgument;
    }
    Queue storage[53];
    auto queues = inputs(data.inputParameterChanges, storage);
    engine.process(musical(data.processContext, processSetup.sampleRate), count, queues,
                   {data.outputEvents, send},
                   {data.outputs, data.symbolicSampleSize == kSample32 ? mix<float> : mix<double>});
    return kResultOk;
}
} // namespace lattice::plugin
