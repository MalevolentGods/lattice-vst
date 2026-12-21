#include "ModuleHost.h"
#include "editor/Layout.h"
#include "engine/Routing.h"
#include "public.sdk/source/common/memorystream.h"
#include "state/Project.h"
using namespace lattice;
using namespace host;
void test() {
    for (int slot = 0; slot < 6; ++slot) {
        CHECK(sendTarget(false, slotX(slot) + 40, slotY(slot) + 122).first == -1);
        for (int field = 0; field < 4; ++field) {
            double x = 490 + field * 145, y = 165 + slot * 41;
            CHECK(sendTarget(false, x, y).first == -1);
            CHECK(sendTarget(true, x, y) == std::pair{slot, field});
        }
    }
    host::visit([](IComponent& c, IAudioProcessor&, IEditController&) {
        FUnknownPtr<IConnectionPoint> link(&c);
        int id = 0;
        auto change = [&](int index, Send route) {
            HostMessage msg;
            msg.setMessageID("lattice.route");
            auto a = msg.getAttributes();
            a->setInt("version", 1);
            a->setInt("generation", 1);
            a->setInt("request", ++id);
            a->setInt("output", 2);
            a->setInt("slot", index);
            a->setInt("enabled", route.enabled);
            a->setInt("channel", route.channel);
            a->setInt("note", route.note);
            a->setInt("velocity", route.velocity);
            return link->notify(&msg) == kResultOk;
        };
        auto saved = [&] {
            MemoryStream out;
            Project p;
            CHECK(c.getState(&out) == kResultOk && parse({out.getData(), size_t(out.getSize())}, p));
            return p;
        };
        auto initial = saved();
        CHECK(initial.value == Performance{});
        CHECK(change(1, {true, 3, 72, 88}));
        CHECK(!change(2, {true, 3, 72, 25}));
        auto p = saved();
        CHECK(p.samples == initial.samples);
        CHECK(p.value.output == Output::both && p.value.slots[1].send == Send{true, 3, 72, 88});
        CHECK(p.value.slots[2].send == Send{true, 10, 42, 100});
        auto bytes = encode(p);
        MemoryStream in(bytes.data(), bytes.size());
        CHECK(c.setState(&in) == kResultOk && saved() == p);
    });
    Activity a;
    a.backpressure = true;
    auto overflow = warning(a);
    a.timingError = true;
    CHECK(!overflow.empty() && !warning(a).empty() && overflow != warning(a));
    CHECK(std::string_view(routingHelp).find("Audio") != std::string_view::npos);
}
