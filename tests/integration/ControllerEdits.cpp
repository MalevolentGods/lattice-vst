#include "ModuleHost.h"
#include "editor/Layout.h"
using namespace host;
struct Handler : IComponentHandler {
    int mapping{}, gestures{};
    tresult PLUGIN_API queryInterface(const TUID, void** out) override {
        *out = nullptr;
        return kNoInterface;
    }
    uint32 PLUGIN_API addRef() override { return 1; }
    uint32 PLUGIN_API release() override { return 1; }
    tresult PLUGIN_API beginEdit(ParamID) override {
        ++gestures;
        return kResultOk;
    }
    tresult PLUGIN_API performEdit(ParamID, double) override {
        ++gestures;
        return kResultOk;
    }
    tresult PLUGIN_API endEdit(ParamID) override {
        ++gestures;
        return kResultOk;
    }
    tresult PLUGIN_API restartComponent(int32 flags) override {
        mapping += bool(flags & kMidiCCAssignmentChanged);
        return kResultOk;
    }
};
void test() {
    lattice::Performance p;
    p.assignments[0] = {22, 10, 7};
    CHECK(lattice::conflict(p, {20, 10, 7}) == 22);
    CHECK(lattice::conflict(p, {22, 10, 7}) == 0);
    visit([](IComponent& c, IAudioProcessor& proc, IEditController& ctl) {
        Handler h;
        CHECK(ctl.setComponentHandler(&h) == kResultOk);
        FUnknownPtr<IConnectionPoint> link(&c);
        FUnknownPtr<IMidiMapping> mapping(&ctl);
        int seq = 0;
        auto assign = [&](int target, int channel, int cc) {
            HostMessage m;
            m.setMessageID("lattice.edit");
            auto a = m.getAttributes();
            a->setInt("generation", 1);
            a->setInt("request", ++seq);
            a->setInt("version", 1);
            a->setInt("output", 0);
            a->setInt("channel", channel);
            a->setInt("target", target);
            a->setInt("cc", cc);
            return link->notify(&m) == kResultOk;
        };
        for (auto param : lattice::parameters)
            if (!param.bypass) {
                ParamID mapped{};
                CHECK(assign(param.id, 1, 7));
                CHECK(mapping->getMidiControllerAssignment(0, 0, 7, mapped) == kResultOk &&
                      mapped == param.proxy());
                CHECK(!assign(param.id == 10 ? 11 : 10, 1, 7));
                CHECK(assign(param.id, 2, 119) && assign(param.id, 0, 0));
                CHECK(mapping->getMidiControllerAssignment(0, 1, 119, mapped) != kResultOk);
            }
        CHECK(h.mapping == 78 && !h.gestures);
        CHECK(!assign(1, 1, 1) && !assign(14, 17, 2) && !assign(12, 16, 120));
        CHECK(assign(20, 2, 13));
        ProcessSetup setup{kRealtime, kSample32, 64, 48000};
        CHECK(proc.setupProcessing(setup) == kResultOk && c.setActive(true) == kResultOk &&
              proc.setProcessing(true) == kResultOk);
        Block b;
        ParameterChanges changes(2);
        for (ParamID id : {1020, 20}) {
            int32 index{};
            auto q = changes.addParameterData(id, index);
            q->addPoint(0, 1, index);
            q->addPoint(63, id == 20 ? 0 : 1, index);
        }
        b.data.inputParameterChanges = &changes;
        CHECK(proc.process(b.data) == kResultOk);
        proc.setProcessing(false);
        c.setActive(false);
        CHECK(assign(20, 0, 0) && ctl.getParamNormalized(20) == 0 && !h.gestures);
        ctl.setComponentHandler(nullptr);
    });
}
