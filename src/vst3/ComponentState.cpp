#include "pluginterfaces/base/ibstream.h"
#include "vst3/Plugin.h"
namespace lattice::plugin {
static bool read(IBStream* stream, Project& project) {
    if (!stream)
        return false;
    std::string bytes;
    char chunk[4096];
    while (true) {
        int32 got{};
        auto result = stream->read(chunk, sizeof chunk, &got);
        if (got < 0 || got > int(sizeof chunk) || bytes.size() + got > maxProject)
            return false;
        if (!got)
            return (result == kResultOk || result == kResultFalse) && parse(bytes, project);
        if (result != kResultOk && result != kResultFalse)
            return false;
        bytes.append(chunk, got);
    }
}
tresult PLUGIN_API Processor::getState(IBStream* stream) {
    if (!stream)
        return kInvalidArgument;
    try {
        std::string bytes = encode(worker.project());
        size_t pos = 0;
        while (pos < bytes.size()) {
            int32 count{}, left = int32(bytes.size() - pos);
            if (stream->write(bytes.data() + pos, left, &count) != kResultOk || count <= 0 ||
                count > left)
                return kResultFalse;
            pos += count;
        }
        return kResultOk;
    } catch (...) {
        return kResultFalse;
    }
}
tresult PLUGIN_API Processor::setState(IBStream* stream) {
    try {
        Project project;
        bool restored = read(stream, project) && worker.restore(std::move(project), active);
        invalidState.store(!restored);
        return restored ? kResultOk : kResultFalse;
    } catch (...) {
        invalidState.store(true);
        return kResultFalse;
    }
}
tresult PLUGIN_API Controller::setComponentState(IBStream* stream) {
    try {
        Project project;
        if (!read(stream, project))
            return kResultFalse;
        mapEdits = {};
        display = project.value;
        activePreset = project.name;
        userBank = display.origin.bank == Bank::user;
        edited = display.pattern != display.origin.baseline;
        pendingPreset.clear();
        for (auto p : lattice::parameters)
            setParamNormalized(p.id, get(display, p.id));
        if (componentHandler)
            componentHandler->restartComponent(kMidiCCAssignmentChanged | kParamValuesChanged);
        return kResultOk;
    } catch (...) {
        return kResultFalse;
    }
}
} // namespace lattice::plugin
