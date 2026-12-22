#include "ModuleHost.h"
#include "SlowDisk.h"
#include "vst3/Identity.h"
using namespace host;

// SDK ParameterValueQueue::addPoint coalesces duplicates. Preserve the raw order.
struct RawChanges : ParameterChanges {
    struct RawQueue : ParameterValueQueue {
        RawQueue(int id, int count, double last) : ParameterValueQueue(id) {
            for (int i = 0; i < count; ++i)
                values.emplace_back(i == count - 1 ? last : 1 - last, 0);
        }
    } queue;
    RawChanges(int id, int count, double last) : queue(id, count, last) {}
    int32 PLUGIN_API getParameterCount() override { return 1; }
    IParamValueQueue* PLUGIN_API getParameterData(int32 i) override { return i ? nullptr : &queue; }
};
static void delayed(IEditController& controller) {
    FUnknownPtr<IConnectionPoint> link(&controller);
    for (auto sequence : {3, 2}) {
        HostMessage copy;
        copy.setMessageID("lattice.snapshot");
        auto a = copy.getAttributes();
        a->setInt("version", 1);
        a->setInt("generation", 1);
        a->setInt("request", sequence);
        a->setInt("sequence", sequence);
        a->setFloat("11", sequence / 4.);
        CHECK(link);
        link->notify(&copy);
        CHECK(controller.getParamNormalized(11) == .75);
    }
}
static auto passage(IAudioProcessor& processor, int size) {
    std::vector<std::tuple<int, int, int>> hits;
    Block b(size);
    for (auto span : timeline::passage) {
        for (int i = 0; i < span.frames; i += size) {
            b.context(timeline::at(span.context, i));
            b.data.numSamples = std::min(size, span.frames - i);
            CHECK(processor.process(b.data) == kResultOk);
            for (int k = 0; k < b.events.getEventCount(); ++k) {
                auto e = b.events.getEventByIndex(k);
                hits.emplace_back(span.frame + i + e->sampleOffset, e->type,
                                  e->type == Event::kNoteOnEvent ? e->noteOn.pitch : e->noteOff.pitch);
            }
        }
    }
    b.context({0, 120, 48000, 0, false});
    CHECK(processor.process(b.data) == kResultOk);
    CHECK(!hits.empty());
    return hits;
}
static void check(IComponent& component, IAudioProcessor& processor, IEditController& controller) {
    unsigned index = 0;
    for (auto p : lattice::parameters)
        for (int proxy = 0; proxy <= int(!p.bypass); ++proxy) {
            ParameterInfo info{};
            CHECK(controller.getParameterInfo(index++, info) == kResultOk);
            CHECK(info.id == (proxy ? p.proxy() : p.id) && info.stepCount == p.steps &&
                  info.flags == p.flags(proxy));
        }
    request(component, 1, 1);
    FUnknownPtr<IMidiMapping> mapping(&controller);
    ParamID mapped{};
    CHECK(mapping && mapping->getMidiControllerAssignment(0, 9, 7, mapped) == kResultTrue &&
          mapped == 1020);
    for (double rate : {44100., 48000., 96000.})
        for (int precision : {kSample32, kSample64}) {
            int mode = precision == kSample64 ? kOffline : kRealtime;
            ProcessSetup setup{mode, precision, 257, rate};
            CHECK(processor.canProcessSampleSize(precision) == kResultOk);
            CHECK(processor.setupProcessing(setup) == kResultOk);
            CHECK(component.setActive(true) == kResultOk);
            CHECK(processor.setProcessing(true) == kResultOk);
            for (int size : {1, 64, 257})
                for (int id : {20, 1020})
                    for (int count : {2, 8, 9})
                        for (double v : {0., 1.}) {
                            Block b(size, precision, mode);
                            lattice::Context c{0, 120, rate};
                            b.context(c);
                            RawChanges reset(20, 1, .5);
                            b.data.numSamples = 0;
                            b.data.inputParameterChanges = &reset;
                            CHECK(processor.process(b.data) == kResultOk);
                            RawChanges changes(id, count, v);
                            b.data.numSamples = size;
                            b.data.inputParameterChanges = &changes;
                            CHECK(processor.process(b.data) == kResultOk);
                            int kick = 0;
                            for (int i = 0; i < b.events.getEventCount(); ++i) {
                                auto e = b.events.getEventByIndex(i);
                                CHECK(e->sampleOffset == 0 && e->type == Event::kNoteOnEvent);
                                kick += e->noteOn.pitch == 36;
                            }
                            CHECK(kick == int(count > 8 || v == 1));
                            int starts = b.events.getEventCount();
                            c.playing = false;
                            b.context(c);
                            b.data.inputParameterChanges = nullptr;
                            b.data.outputEvents = nullptr;
                            CHECK(processor.process(b.data) == kResultOk);
                            EventList full(0);
                            b.data.outputEvents = &full;
                            CHECK(processor.process(b.data) == kResultOk);
                            b.data.outputEvents = &b.events;
                            CHECK(processor.process(b.data) == kResultOk);
                            CHECK(b.events.getEventCount() == starts);
                            for (int i = 0; i < starts; ++i)
                                CHECK(b.events.getEventByIndex(i)->type == Event::kNoteOffEvent);
                            b.events.clear();
                            CHECK(processor.process(b.data) == kResultOk &&
                                  b.events.getEventCount() == 0);
                        }
            if (rate == 48000 && precision == kSample32) {
                auto a = passage(processor, 64), b = passage(processor, 257);
                auto [x, y] = std::mismatch(a.begin(), a.end(), b.begin(), b.end());
                if (x != a.end() && y != b.end()) {
                    auto [i, j, k] = *x;
                    auto [l, m, n] = *y;
                    fprintf(stderr, "Mismatch %d %d %d vs %d %d %d\n", i, j, k, l, m, n);
                }
                CHECK(a == b);
            }
            CHECK(processor.setProcessing(false) == kResultOk);
            CHECK(component.setActive(false) == kResultOk);
        }
    delayed(controller);
}
static void presets(IComponent& component, IAudioProcessor& processor, IEditController& controller) {
    ProcessSetup setup{kRealtime, kSample32, 257, 48000};
    CHECK(processor.setupProcessing(setup) == kResultOk && component.setActive(true) == kResultOk &&
          processor.setProcessing(true) == kResultOk);
    FUnknownPtr<IConnectionPoint> link(&component);
    int id = 0;
    auto msg = [&](int index, int64 frame = -1) {
        HostMessage message;
        message.setMessageID(index < 0 ? "lattice.poll" : "lattice.preset");
        auto a = message.getAttributes();
        a->setInt("version", 1);
        a->setInt("generation", 1);
        a->setInt("request", ++id);
        a->setInt("factory", index);
        if (frame >= 0)
            a->setInt("frame", frame);
        CHECK(link->notify(&message) == kResultOk);
    };
    Block b;
    int pos = 0;
    auto to = [&](int end, int size = 257) {
        while (pos < end) {
            b.data.numSamples = std::min(end - pos, size);
            b.context(timeline::at({}, pos));
            CHECK(processor.process(b.data) == kResultOk);
            pos += b.data.numSamples;
        }
        msg(-1);
    };
    to(2999);
    msg(1);
    to(3001);
    CHECK(receipt.acceptedAt == 2999 && receipt.switchedAt == 3000);
    msg(4, 4001);
    to(8001, 64);
    CHECK(receipt.acceptedAt == 4001 && receipt.switchedAt == 8000 && !receipt.late);
    msg(0, 7000);
    to(9001);
    CHECK(receipt.acceptedAt == 8001 && receipt.late && receipt.switchedAt == 9000);
    request(component, ++id, 1, 20);
    HostMessage edit;
    edit.setMessageID("lattice.edit");
    auto a = edit.getAttributes();
    a->setInt("version", 1);
    a->setInt("generation", 1);
    a->setInt("request", ++id);
    a->setInt("output", 1);
    a->setInt("target", 22);
    a->setInt("channel", 10);
    a->setInt("cc", 8);
    CHECK(link->notify(&edit) == kResultOk);
    msg(0, 12000);
    to(12000);
    ParameterChanges edits(3);
    for (ParamID target : {1020, 1022, 22}) {
        int32 i = 0;
        edits.addParameterData(target, i)->addPoint(0, target == 22 ? 0. : 1., i);
    }
    b.data.inputParameterChanges = &edits;
    to(12001);
    CHECK(receipt.switchedAt == 12000);
    CHECK(controller.getParamNormalized(20) == 1 && controller.getParamNormalized(21) == .5 &&
          controller.getParamNormalized(22) == 0);
    processor.setProcessing(false);
    component.setActive(false);
}
#include "media/SampleWorker.h"
#include "pluginterfaces/gui/iplugview.h"
#include "pluginterfaces/gui/iplugviewcontentscalesupport.h"
#include <cstdlib>
void* makeParent();
void closeParent(void*);
struct Resize : IPlugFrame {
    bool accept = true;
    tresult PLUGIN_API queryInterface(const TUID, void** out) override {
        *out = nullptr;
        return kNoInterface;
    }
    uint32 PLUGIN_API addRef() override { return 1; }
    uint32 PLUGIN_API release() override { return 1; }
    tresult PLUGIN_API resizeView(IPlugView* v, ViewRect* size) override {
        return accept ? v->onSize(size) : kResultFalse;
    }
};
static void performance(IComponent& component, IAudioProcessor& processor, IEditController& controller) {
    ProcessSetup setup{kRealtime, kSample32, 257, 48000};
    CHECK(processor.setupProcessing(setup) == kResultOk);
    Resize resize;
    auto view = owned(controller.createView(ViewType::kEditor));
    FUnknownPtr<IPlugViewContentScaleSupport> scale(view);
    CHECK(view && scale && view->setFrame(&resize) == kResultOk);
    void* parent = std::getenv("LATTICE_NATIVE_VIEW") ? makeParent() : nullptr;
    CHECK(parent || !std::getenv("LATTICE_NATIVE_VIEW"));
    auto run = [&](int size, bool open) {
        request(component, int(receipt.request + 1), 1, 20);
        CHECK(component.setActive(true) == kResultOk && processor.setProcessing(true) == kResultOk);
        std::vector<std::tuple<int, int, int>> trace;
        Block b;
        for (auto span : timeline::passage) {
            if (open) {
#ifdef _WIN32
                auto type = kPlatformTypeHWND;
#else
                auto type = kPlatformTypeNSView;
#endif
                if (parent)
                    CHECK(view->attached(parent, type) == kResultOk);
                for (float z : {1.25f, 1.5f, 1.f}) {
                    CHECK(scale->setContentScaleFactor(z) == kResultOk);
                    resize.accept = false;
                    CHECK(scale->setContentScaleFactor(2) != kResultOk);
                    resize.accept = true;
                    ViewRect r;
                    CHECK(view->getSize(&r) == kResultOk && r.getWidth() == int(1080 * z) &&
                          r.getHeight() == int(760 * z));
                }
            }
            if (span.frame == 192000) {
                HostMessage m;
                m.setMessageID("lattice.edit");
                auto a = m.getAttributes();
                a->setInt("version", 1);
                a->setInt("request", receipt.request + 1);
                a->setInt("generation", 1);
                a->setInt("target", 20);
                a->setInt("channel", 0);
                a->setInt("cc", 0);
                a->setInt("output", 1);
                CHECK(FUnknownPtr<IConnectionPoint>(&component)->notify(&m) == kResultOk);
            }
            for (int i = 0; i < span.frames;) {
                int base = i + span.frame;
                int n = std::min(size, span.frames - i);
                if (base < 2999)
                    n = std::min(n, 2999 - base);
                if (base == 2999)
                    n = 1;
                ParameterChanges edits(12);
                auto change = [&](int at, ParamID param, double v) {
                    if (at < base || at >= base + n)
                        return;
                    int32 index{};
                    edits.addParameterData(param, index)->addPoint(at - base, v, index);
                };
                change(0, 10, 0);
                change(0, 13, 0);
                change(0, 14, 1);
                change(0, 20, .5);
                change(0, 22, .5);
                change(24000, 1020, 1);
                change(48000, 22, 0);
                change(96000, 13, 1);
                change(144000, 14, .8);
                change(192000, 1020, 0);
                change(576000, 10, 1);
                change(704064, 10, 0);
                for (int offset : {0, n - 1}) {
                    double v = std::min(1., (base + offset) / 192000.);
                    change(base + offset, 11, v);
                    change(base + offset, 12, 1 - v);
                }
                b.data.inputParameterChanges = &edits;
                b.context(timeline::at(span.context, i));
                b.data.numSamples = n;
                CHECK(processor.process(b.data) == kResultOk);
                for (int j = 0; j < b.events.getEventCount(); ++j) {
                    auto e = b.events.getEventByIndex(j);
                    trace.emplace_back(base + e->sampleOffset, e->type,
                                       e->type == Event::kNoteOnEvent ? e->noteOn.pitch
                                                                      : e->noteOff.pitch);
                }
                i += n;
            }
            if (open && parent)
                CHECK(view->removed() == kResultOk);
        }
        b.data.inputParameterChanges = nullptr;
        b.context({.playing = false});
        CHECK(processor.process(b.data) == kResultOk);
        for (int i = 0; i < b.events.getEventCount(); ++i)
            trace.emplace_back(960064, Event::kNoteOffEvent, b.events.getEventByIndex(i)->noteOff.pitch);
        CHECK(processor.setProcessing(false) == kResultOk && component.setActive(false) == kResultOk);
        return trace;
    };
    std::vector<std::tuple<int, int, int>> a;
    {
        SlowDisk disk;
        disk.start(component, 1, 1);
        a = run(64, true);
    }
    auto b = run(257, false);
    CHECK(a == b && !a.empty());
    fprintf(stderr, "%zu matched events, native view %s\n", a.size(), parent ? "attached" : "disabled");
    view->setFrame(nullptr);
    if (parent)
        closeParent(parent);
}

#include "public.sdk/source/common/memorystream.h"
static void recall(IComponent& c, IAudioProcessor& proc, IEditController& ctl) {
    ProcessSetup setup{kRealtime, kSample32, 257, 48000};
    CHECK(proc.setupProcessing(setup) == kResultOk);
    request(c, 1, 1);
    CHECK(c.setActive(true) == kResultOk && proc.setProcessing(true) == kResultOk);
    Block b;
    CHECK(proc.process(b.data) == kResultOk);
    int held = b.events.getEventCount();
    CHECK(held > 0);
    lattice::Project song;
    song.value.assignments[0] = {22, 7, 9};
    song.value.output = lattice::Output::midi;
    song.value.pattern.map.x = .875;
    auto bytes = encode(song);
    MemoryStream stream(bytes.data(), bytes.size());
    CHECK(c.setState(&stream) == kResultOk);
    b.context({.03, 120, 48000, 720});
    CHECK(proc.process(b.data) == kResultOk);
    CHECK(b.events.getEventCount() == held);
    for (int i = 0; i < held; ++i)
        CHECK(b.events.getEventByIndex(i)->type == Event::kNoteOffEvent);
    stream.seek(0, 0, nullptr);
    CHECK(ctl.setComponentState(&stream) == kResultOk);
    FUnknownPtr<IMidiMapping> map(&ctl);
    ParamID id{};
    CHECK(map->getMidiControllerAssignment(0, 6, 9, id) == kResultOk && id == 1022);
    CHECK(map->getMidiControllerAssignment(0, 9, 7, id) != kResultOk);
    for (int size : {64, 257}) {
        Block chunk(size);
        ParameterChanges changes(1);
        int32 index{};
        changes.addParameterData(1, index)->addPoint(0, 1, index);
        chunk.data.inputParameterChanges = &changes;
        CHECK(proc.process(chunk.data) == kResultOk && chunk.events.getEventCount() == 0);
        chunk.context({.125, 120, 48000, 3000});
        chunk.time.state = ProcessContext::kPlaying;
        ParameterChanges enable(1);
        enable.addParameterData(1, index)->addPoint(0, 0, index);
        chunk.data.inputParameterChanges = &enable;
        CHECK(proc.process(chunk.data) == kResultOk && chunk.events.getEventCount() == 0);
        chunk.data.inputParameterChanges = nullptr;
        chunk.context({.127, 120, 48000, 3048});
        CHECK(proc.process(chunk.data) == kResultOk && chunk.events.getEventCount() == 0);
        chunk.context({});
        CHECK(proc.process(chunk.data) == kResultOk && chunk.events.getEventCount() > 0);
        chunk.context({.playing = false});
        CHECK(proc.process(chunk.data) == kResultOk);
    }
    MemoryStream out;
    CHECK(c.getState(&out) == kResultOk && std::string_view(out.getData(), out.getSize()) == bytes);
    proc.setProcessing(false);
    c.setActive(false);
}

#include "pluginterfaces/base/keycodes.h"
static void keyboard(IComponent& c, IAudioProcessor& proc, IEditController& ctl) {
    ProcessSetup setup{kRealtime, kSample32, 64, 48000};
    CHECK(proc.setupProcessing(setup) == kResultOk && c.setActive(true) == kResultOk);
    CHECK(proc.setProcessing(true) == kResultOk);
    auto parent = makeParent();
    auto view = owned(ctl.createView(ViewType::kEditor));
#ifdef _WIN32
    auto type = kPlatformTypeHWND;
#else
    auto type = kPlatformTypeNSView;
#endif
    CHECK(view->attached(parent, type) == kResultOk);
    CHECK(view->onFocus(true) == kResultOk);
    auto key = [&](int k, int mods = 0) {
        if (view->onKeyDown(0, k, mods) != kResultTrue)
            throw std::runtime_error("Unhandled editor key " + std::to_string(k));
    };
    auto letter = [&](char ch) { CHECK(view->onKeyDown(ch, 0, 0) == kResultTrue); };
    auto snapshot = [&] {
        Block b;
        b.context({.playing = false});
        CHECK(proc.process(b.data) == kResultOk);
        MemoryStream saved;
        CHECK(c.getState(&saved) == kResultOk);
        lattice::Project p;
        CHECK(lattice::parse({saved.getData(), size_t(saved.getSize())}, p));
        return p;
    };
    // Bypass, mode, then Map X. Assign channel 2 / CC 11 and clear it.
    key(KEY_TAB);
    key(KEY_TAB);
    key(KEY_TAB);
    // Delay host delivery of both axis edits until after a playing snapshot.
    Block playing;
    playing.context({.playing = true});
    CHECK(proc.process(playing.data) == kResultOk);
    key(KEY_UP);
    double x = ctl.getParamNormalized(11);
    key(KEY_TAB);
    key(KEY_DOWN);
    double y = ctl.getParamNormalized(12);
    key(KEY_TAB, kShiftKey);
    CHECK(x > .5 && y < .5);
    auto poll = [&] {
        HostMessage message;
        message.setMessageID("lattice.poll");
        auto a = message.getAttributes();
        a->setInt("version", 1);
        a->setInt("generation", 1);
        a->setInt("request", receipt.request + 1);
        FUnknownPtr<IConnectionPoint> link(&c);
        CHECK(link && link->notify(&message) == kResultOk);
    };
    poll();
    CHECK(ctl.getParamNormalized(11) == x && ctl.getParamNormalized(12) == y);
    auto processAxis = [&](int id, double value) {
        RawChanges changes(id, 1, value);
        playing.data.inputParameterChanges = &changes;
        CHECK(proc.process(playing.data) == kResultOk);
        poll();
    };
    processAxis(11, x);
    CHECK(ctl.getParamNormalized(12) == y);
    processAxis(12, y);
    processAxis(11, .25);
    processAxis(12, .75);
    CHECK(ctl.getParamNormalized(11) == .25 && ctl.getParamNormalized(12) == .75);

    letter('m');
    key(KEY_UP);
    key(KEY_TAB);
    key(KEY_UP, kShiftKey);
    key(KEY_TAB);
    key(KEY_RETURN);
    auto mapped = snapshot().value;
    CHECK(mapped.mapped(11));
    CHECK(mapped.assignments[0] == lattice::Assignment{11, 2, 11});
    letter('m');
    key(KEY_TAB, kShiftKey);
    key(KEY_TAB, kShiftKey);
    key(KEY_RETURN);
    CHECK(!snapshot().value.mapped(11));
    letter('r');
    key(KEY_TAB);
    key(KEY_UP);
    key(KEY_UP);
    CHECK(snapshot().value.slots[0].send.channel == 12);
    key(KEY_ESCAPE);
    letter('b');
    if (std::getenv("LATTICE_KEYBOARD_FIXTURE")) {
        key(KEY_RETURN); // Select the single file, then choose the second slot.
        key(KEY_TAB);
        key(KEY_RETURN);
        auto kit = snapshot();
        for (int i = 0; i < 200 && (!kit.samples[1] || kit.samples[1]->name != "1-int.wav"); ++i) {
            std::this_thread::sleep_for(std::chrono::milliseconds(5));
            kit = snapshot();
        }
        CHECK(kit.samples[0] && kit.samples[0]->name == "Kick 01.wav" && kit.samples[1] &&
              kit.samples[1]->name == "1-int.wav");
    }
    key(KEY_TAB, kShiftKey); // Done
    key(KEY_RETURN);
    letter('p');
    key(KEY_DOWN);
    key(KEY_RETURN);
    CHECK(snapshot().name == "Four Corners");
    CHECK(view->removed() == kResultOk);
    closeParent(parent);
    proc.setProcessing(false);
    c.setActive(false);
}

void test() {
    if (std::getenv("LATTICE_NATIVE_VIEW"))
        visit(keyboard);
    visit(recall);
    visit(performance);
    visit(presets);
    visit(check);
}
