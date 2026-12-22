#pragma once
#include "core/Preset.h"
#include "editor/MapEdit.h"
#include "engine/Engine.h"
#include "media/SampleWorker.h"
#include "pluginterfaces/vst/ivstparameterchanges.h"
#include "public.sdk/source/vst/vstaudioeffect.h"
#include "public.sdk/source/vst/vsteditcontroller.h"
namespace lattice::plugin {
using namespace Steinberg;
using namespace Steinberg::Vst;
inline FUID uid(ClassId id) {
    return FUID(id[0], id[1], id[2], id[3]);
}
bool send(void*, Note);
struct Processor final : AudioEffect {
    Engine engine;
    Snapshot queuedEdits;
    SampleWorker worker{engine};
    Processor();
    tresult PLUGIN_API getState(IBStream*) override;
    tresult PLUGIN_API setState(IBStream*) override;
    std::atomic<bool> invalidState{};
    bool active{};
    tresult PLUGIN_API setActive(TBool) override;
    tresult PLUGIN_API notify(IMessage*) override;
    tresult PLUGIN_API initialize(FUnknown*) override;
    tresult PLUGIN_API canProcessSampleSize(int32) override;
    tresult PLUGIN_API setupProcessing(ProcessSetup&) override;
    tresult PLUGIN_API setProcessing(TBool) override;
    tresult PLUGIN_API process(ProcessData&) override;
    tresult PLUGIN_API setBusArrangements(SpeakerArrangement*, int32, SpeakerArrangement*,
                                          int32) override;
};
struct Controller final : EditController, IMidiMapping {
    tresult PLUGIN_API initialize(FUnknown*) override;
    tresult PLUGIN_API getMidiControllerAssignment(int32, int16, CtrlNumber, ParamID&) override;
    DEFINE_INTERFACES
    DEF_INTERFACE(IMidiMapping)
    END_DEFINE_INTERFACES(EditController)
    REFCOUNT_METHODS(EditController)
    tresult PLUGIN_API setComponentState(IBStream*) override;
    Performance display;
    std::array<MapAxisEdit, 2> mapEdits{};
    void finishEdit(int id);
    Activity activity;
    std::array<std::string, 6> names, status, errors, proposed, digests, references;
    bool invalidState{};
    int64 nextId{};
    std::string activePreset = "Init", pendingPreset;
    int64 switched{};
    bool edited{}, userBank{};
    bool preset(int, const Preset& p = {}, bool save = false);
    bool assign(Assignment);
    bool routing(Output, int, Send);
    bool rack(int, int, const std::string& path = {});
    IPlugView* PLUGIN_API createView(FIDString) override;
    int64 generation{}, sequence{-1}, request{}, effective{}, routeAck{};
    tresult PLUGIN_API notify(IMessage*) override;
    tresult refresh(int64);
};
std::span<const Queue> inputs(IParameterChanges*, Queue (&)[53]);
} // namespace lattice::plugin
