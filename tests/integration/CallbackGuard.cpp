#include "ModuleHost.h"
#include "SlowDisk.h"
#include "engine/Engine.h"
#include "pluginterfaces/gui/iplugview.h"
#include <atomic>
#include <future>
#include <thread>
using namespace host;
#if __APPLE__
void* makeParent();
void closeParent(void*);
extern "C" void guardBegin();
extern "C" unsigned guardEnd();
#else
// Functional callback exercise only outside the macOS instrumentation run.
static void guardBegin() {
}
static unsigned guardEnd() {
    return 0;
}
#endif

static void check(IComponent& component, IAudioProcessor& processor, IEditController&) {
    ProcessSetup setup{kRealtime, kSample32, 64, 48000};
    CHECK(processor.setupProcessing(setup) == kResultOk);
    CHECK(component.setActive(true) == kResultOk);
    for (int i = 1; i <= 16; ++i)
        request(component, i, 1);
    Block b;
    lattice::Engine local;
    lattice::Performance edit;
    edit.output = lattice::Output::midi;
    for (int i = 1; i <= 16; ++i)
        CHECK(local.coordinator.submit(edit, 1, i));
    CHECK(!local.coordinator.submit(edit, 1, 17));
    std::promise<void> ready;
    std::jthread worker([&](std::stop_token stop) {
        local.coordinator.save([&](auto&) {
            ready.set_value();
            while (!stop.stop_requested())
                std::this_thread::sleep_for(std::chrono::milliseconds(1));
        });
    });
    ready.get_future().wait();
    guardBegin();
    local.process({}, 64, {}, {});
    auto start = processor.setProcessing(true);
    auto played = processor.process(b.data);
    b.data.numSamples = 0;
    auto flush = processor.process(b.data);
    b.data.numSamples = 257;
    auto large = processor.process(b.data);
    b.bus.channelBuffers32 = nullptr;
    auto bad = processor.process(b.data);
    auto stop = processor.setProcessing(false);
    auto count = guardEnd();
    CHECK(local.coordinator.current.ack == 16 && local.activity.backpressure);
    CHECK(count == 0 && start == kResultOk && stop == kResultOk);
    CHECK(played == kResultOk && flush == kResultOk && large == kResultOk && bad != kResultOk);
    CHECK(component.setActive(false) == kResultOk);
}
#if __APPLE__
static void churn(IComponent& c, IAudioProcessor& proc, IEditController& ctl) {
    ProcessSetup setup{kRealtime, kSample32, 64, 48000};
    CHECK(proc.setupProcessing(setup) == kResultOk && c.setActive(true) == kResultOk);
    CHECK(proc.setProcessing(true) == kResultOk);
    auto parent = std::getenv("LATTICE_NATIVE_VIEW") ? makeParent() : nullptr;
    {
        SlowDisk disk;
        disk.start(c, 1, 1);
        Block b;
        for (int i = 0; i < 10; ++i) {
            auto view = owned(i % 2 ? nullptr : ctl.createView("editor"));
            if (i % 2 == 0)
                CHECK(view && (!parent || view->attached(parent, kPlatformTypeNSView) == kResultOk));
            b.context(timeline::at({}, i * 64));
            guardBegin();
            auto result = proc.process(b.data);
            auto count = guardEnd();
            CHECK(result == kResultOk && count == 0 && diskState() == 2);
            if (view && parent)
                CHECK(view->removed() == kResultOk);
        }
    }
    if (parent)
        closeParent(parent);
    CHECK(proc.setProcessing(false) == kResultOk && c.setActive(false) == kResultOk);
}
#endif
static void stress() {
    using namespace lattice;
    Engine e;
    e.prepare(48000);
    auto sample = []() {
        auto s = std::make_unique<Sample>();
        s->rate = 96000;
        s->left.assign(2880000, .2f);
        s->right.assign(2880000, -.2f);
        return s;
    };
    Performance p;
    p.output = Output::both;
    p.pattern.mode = Mode::euclidean;
    p.pattern.euclidean.length.fill(1);
    p.pattern.euclidean.density.fill(1);
    for (auto& slot : p.slots)
        slot.sample = e.pool.store(sample());
    e.restore(p, true);
    guardBegin();
    e.acceptRestore();
    auto count = guardEnd();
    CHECK(count == 0);
    e.preview(0);
    int accepted = 0;
    Writer sink{&accepted, [](void* ptr, Note) {
                    ++*static_cast<int*>(ptr);
                    return true;
                }};
    guardBegin();
    e.process({}, 64, {}, sink);
    count = guardEnd();
    CHECK(count == 0 && accepted == 6 && e.activity.starts[0] == 2);
    for (int i = 1; i < 6; ++i)
        CHECK(e.activity.starts[i] == 1);
    e.pool.offer(2, e.pool.store(sample()));
    std::promise<void> stalled;
    std::jthread reader([&](std::stop_token stop) {
        e.coordinator.editor([&](auto&) {
            stalled.set_value();
            while (!stop.stop_requested())
                std::this_thread::sleep_for(std::chrono::milliseconds(1));
        });
    });
    stalled.get_future().wait();
    for (int i = 1; i <= 16; ++i)
        CHECK(e.select({}, 2, i, 9000 + i));
    CHECK(!e.select({}, 2, 17));
    guardBegin();
    e.process(timeline::at({}, 64), 3000, {}, {});
    bool refused = e.activity.backpressure;
    e.process(timeline::at({}, 3064), 64, {}, sink);
    e.interrupt();
    count = guardEnd();
    CHECK(count == 0 && refused && accepted == 12);
}

void test() {
    stress();
#if __APPLE__
    guardBegin();
    auto volatile allocate = &std::malloc;
    auto volatile release = &std::free;
    release(allocate(11));
    CHECK(guardEnd() >= 2);
    visit(churn);
#endif
    visit(check);
}
