#include "ModuleHost.h"
#include "Test.h"
#include "editor/MapEdit.h"
#include "editor/Rack.h"
#include "media/SampleWorker.h"
#include "pluginterfaces/gui/iplugview.h"
#include "public.sdk/source/common/memorystream.h"
#include "state/Project.h"
#include <thread>
using namespace lattice;
#ifdef _WIN32
void* makeParent();
void closeParent(void*);
void dropFile(void*);
#endif
void test() {
    FileList list;
    list.open(FIXTURES);
    CHECK(list.files.size() >= 20);
    CHECK(list.index(80, 150) == 0 && list.index(555, 150) == 6 && list.index(80, 91) == -1);
    list.page = 1;
    CHECK(list.index(80, 150) == 12);
    list.open(std::filesystem::path(FIXTURES) / "missing");
    CHECK(list.files.empty() && list.index(80, 150) == -1);
    for (int i = 0; i < 6; ++i) {
        CHECK(fileTarget(slotX(i) + 34, slotY(i) + 18) == i);
        CHECK(fileTarget(slotX(i) + 34, slotY(i) + 52) == i);
        CHECK(fileTarget(slotX(i) + 34, slotY(i) + 92) == -1);
        CHECK(dropSlot(135 + 350 * (i % 3), 465 + 155 * (i / 3)) == i);
        CHECK(role(i, Mode::map).find(i < 3 ? "Main" : "Accent") != std::string::npos);
        CHECK(role(i, Mode::euclidean).find(i < 3 ? "Main" : "Cycle start") != std::string::npos);
    }
    CHECK(dropSlot(0, 0) == -1);
    CHECK(fileTarget(60, 480) == 0 && fileTarget(60, 510) == -1 && fileTarget(800, 630) == 5);
    using namespace std::chrono_literals;
    auto now = std::chrono::steady_clock::now();
    MapAxisEdit axis;
    axis.begin();
    CHECK(axis.reconcile(.3, .3, now) == .3);
    CHECK(axis.reconcile(.8, .3, now + 1s) == .8);
    axis.release(now + 1s);
    CHECK(axis.reconcile(.8, .4, now + 1033ms) == .8);
    CHECK(axis.reconcile(.8, .4, now + 1200ms) == .4);
    CHECK(mapPoint(534, 197) == std::array{.5, .5});
    CHECK(mapPoint(217, 86) == std::array{0., 1.});
    Activity activity{};
    activity.paths[1] = 1;
    activity.starts[2] = 1;
    Lights lights;
    lights.update(activity, true);
    CHECK(lights.path[1] == 0 && lights.onset[2] == 0);
    activity.paths[4]++;
    activity.starts[5]++;
    lights.update(activity, false);
    CHECK(lights.path[4] == 1 && lights.onset[4] == 0 && lights.path[5] == 0 && lights.onset[5] == 1);
    lights.update(activity, false);
    CHECK(lights.onset[5] < 1);
    {
        Engine rack;
        SampleWorker worker(rack);
        auto assign = [&](std::string name) {
            CHECK(worker.drop(4, {std::string(FIXTURES) + "/" + name}));
            worker.wait();
        };
        assign("1-int.wav");
        CHECK(worker.state().slots[4].status == "Loading");
        rack.process({}, 1, {}, {});
        assign("2-vbr.mp3");
        rack.process({}, 1, {}, {});
        auto ready = worker.state();
        CHECK(ready.slots[4].status == "Ready" && ready.slots[4].ref.name == "2-vbr.mp3");
        assign("broken.wav");
        rack.process({}, 1, {}, {});
        auto failed = worker.state();
        CHECK(failed.slots[4].ref == ready.slots[4].ref && !failed.errors[4].empty());
        CHECK(!worker.drop(4, {"one", "two"}));
        CHECK(worker.state().errors[4] == "Drop one local file");
        for (int i = 0; i < 6; ++i)
            if (i != 4) {
                CHECK(failed.slots[i].status == "Empty" && failed.errors[i].empty());
            }
    }
    host::visit([](host::IComponent& component, host::IAudioProcessor& processor,
                   host::IEditController& c) {
        using namespace host;
        FUnknownPtr<IConnectionPoint> link(&component);
        int requestId = 1;
        auto action = [&](int op, int slot, std::string path = "") {
            HostMessage message;
            message.setMessageID("lattice.rack");
            auto a = message.getAttributes();
            a->setInt("version", 1);
            a->setInt("generation", 1);
            a->setInt("request", requestId++);
            a->setInt("slot", slot);
            a->setInt("action", op);
            if (!path.empty())
                a->setBinary("path", path.data(), uint32(path.size()));
            return link->notify(&message);
        };
        ProcessSetup setup{kRealtime, kSample32, 64, 48000};
        CHECK(processor.setupProcessing(setup) == kResultOk && component.setActive(true) == kResultOk);
        CHECK(processor.setProcessing(true) == kResultOk);
        Block b;
        b.context({0, 120, 48000, 0, false});
        for (int i = 0; i < 6; ++i) {
            CHECK(action(2, i) == kResultOk);
            CHECK(processor.process(b.data) == kResultOk);
            CHECK(b.bus.silenceFlags == 0 && b.events.getEventCount() == 0);
            CHECK(processor.setProcessing(false) == kResultOk);
            CHECK(processor.setProcessing(true) == kResultOk);
        }
#ifdef _WIN32
        if (std::getenv("LATTICE_NATIVE_DROP")) {
            auto parent = makeParent();
            auto native = Steinberg::owned(c.createView("editor"));
            CHECK(native->attached(parent, kPlatformTypeHWND) == kResultOk);
            dropFile(parent);
            CHECK(native->removed() == kResultOk);
            closeParent(parent);
            requestId = int(receipt.request) + 1;
        } else
#endif
            CHECK(action(1, 0, std::string(FIXTURES) + "/1-int.wav") == kResultOk);
        bool ready = false;
        for (int i = 0; i < 200 && !ready; ++i) {
            std::this_thread::sleep_for(std::chrono::milliseconds(5));
            CHECK(processor.process(b.data) == kResultOk);
            MemoryStream saved;
            CHECK(component.getState(&saved) == kResultOk);
            Project p;
            CHECK(parse({saved.getData(), size_t(saved.getSize())}, p));
            ready = p.samples[0] && p.samples[0]->name == "1-int.wav";
            CHECK(p.samples[1] && p.samples[1]->name == "Snare 02.wav");
        }
        CHECK(ready);
        // Isolate the replaced voice for the clear-to-silence check.
        for (int i = 1; i < 6; ++i)
            CHECK(action(3, i) == kResultOk);
        CHECK(action(2, 0) == kResultOk && processor.process(b.data) == kResultOk);
        CHECK(b.bus.silenceFlags == 0 && b.events.getEventCount() == 0);
        b.context({});
        auto playingView = Steinberg::owned(c.createView("editor"));
        CHECK(playingView && processor.process(b.data) == kResultOk);
        playingView = nullptr;
        b.context(timeline::at({}, 64));
        CHECK(processor.process(b.data) == kResultOk && b.bus.silenceFlags == 0);
        CHECK(action(3, 0) == kResultOk && processor.process(b.data) == kResultOk);
        CHECK(b.bus.silenceFlags == 3);
        CHECK(processor.setProcessing(false) == kResultOk && component.setActive(false) == kResultOk);
        auto view = Steinberg::owned(c.createView("editor"));
        Steinberg::ViewRect size{};
        CHECK(view && view->getSize(&size) == Steinberg::kResultOk);
        CHECK(size.getWidth() == 1080 && size.getHeight() == 760);
    });
}
