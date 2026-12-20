#include "public.sdk/source/main/pluginfactory.h"
#include "public.sdk/source/vst/vstaudioeffect.h"
#include "public.sdk/source/vst/vsteditcontroller.h"
#include "vst3/Identity.h"
#include "vst3/Plugin.h"
using namespace Steinberg;
using namespace Steinberg::Vst;
using namespace lattice;
using namespace lattice::plugin;
static FUnknown* makeProcessor(void*) {
    return static_cast<IComponent*>(new Processor);
}
static FUnknown* makeController(void*) {
    return static_cast<IEditController*>(new Controller);
}
BEGIN_FACTORY_DEF(LATTICE_PUBLISHER, "", "")
DEF_CLASS2(INLINE_UID_FROM_FUID(uid(processorId)), PClassInfo::kManyInstances, kVstAudioEffectClass,
           "Lattice", Vst::kDistributable, "Instrument|Drum", LATTICE_VERSION, kVstVersionString, makeProcessor)
DEF_CLASS2(INLINE_UID_FROM_FUID(uid(controllerId)), PClassInfo::kManyInstances,
           kVstComponentControllerClass, "Lattice Controller", 0, "", LATTICE_VERSION, kVstVersionString,
           makeController)
END_FACTORY
