#include "ModuleHost.h"
#include "Test.h"
#include "pluginterfaces/vst/ivstaudioprocessor.h"
#include "pluginterfaces/vst/ivsteditcontroller.h"
#include "public.sdk/source/vst/hosting/connectionproxy.h"
#include "public.sdk/source/vst/hosting/hostclasses.h"
#include "public.sdk/source/vst/hosting/module.h"
#include "public.sdk/source/vst/hosting/plugprovider.h"
#include "vst3/Identity.h"
using namespace Steinberg;
using namespace Steinberg::Vst;
struct Observer : ConnectionProxy {
    using ConnectionProxy::ConnectionProxy;
    tresult PLUGIN_API notify(IMessage* message) override {
        auto a = message->getAttributes();
        auto& r = host::receipt;
        if (a) {
            a->getInt("accepted", r.accepted);
            a->getInt("acceptedAt", r.acceptedAt);
            a->getInt("switched", r.switched);
            a->getInt("switchedAt", r.switchedAt);
            a->getInt("late", r.late);
            a->getInt("request", r.request);
        }
        return ConnectionProxy::notify(message);
    }
};
struct Instrument : PlugProvider {
    using PlugProvider::PlugProvider;
    void observe() {
        CHECK(componentCP->disconnect());
        componentCP = owned(new Observer(FUnknownPtr<IConnectionPoint>(component)));
        CHECK(componentCP->connect(FUnknownPtr<IConnectionPoint>(controller)) == kResultOk);
    }
};
void host::visit(Visit check) {
    std::string error;
    auto module = VST3::Hosting::Module::create(LATTICE_MODULE, error);
    if (!module)
        throw std::runtime_error(error);
    auto& factory = module->getFactory();
    CHECK(factory.info().vendor() == "Malevolent Gods");
    auto classes = factory.classInfos();
    for (const auto& entry : classes)
        CHECK(entry.version() == LATTICE_VERSION);
    CHECK(classes.size() == 2 && classes.front().name() == "Lattice");
    CHECK(classes.front().subCategoriesString() == "Instrument|Drum");
    auto uid = [](lattice::ClassId id) { return VST3::UID(id[0], id[1], id[2], id[3]); };
    CHECK(classes[0].ID() == uid(lattice::processorId));
    CHECK(classes[1].ID() == uid(lattice::controllerId));
    HostApplication host;
    PluginContextFactory::instance().setPluginContext(&host);
    Instrument provider(factory, classes.front());
    CHECK(provider.initialize());
    provider.observe();
    receipt = {};
    auto component = provider.getComponentPtr();
    CHECK(component && component->getBusCount(kAudio, kOutput) == 1);
    CHECK(component->getBusCount(kAudio, kInput) == 0);
    auto controller = provider.getControllerPtr();
    CHECK(controller && controller->getParameterCount() == 53);
    FUnknownPtr<IAudioProcessor> processor(component);
    CHECK(processor && processor->getLatencySamples() == 0);
    for (auto direction : {kInput, kOutput}) {
        BusInfo info{};
        CHECK(component->getBusCount(kEvent, direction) == 1);
        CHECK(component->getBusInfo(kEvent, direction, 0, info) == kResultOk && info.channelCount == 16);
    }
    check(*component, *processor, *controller);
    PluginContextFactory::instance().setPluginContext(nullptr);
}
