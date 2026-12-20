#include "SlowDisk.h"
#include "media/SampleWorker.h"
#include "pluginterfaces/gui/iplugview.h"
#include "public.sdk/source/common/memorystream.h"
#include <CoreFoundation/CoreFoundation.h>
#include <fstream>
#include <future>
#include <iostream>
using namespace host;
using Clock = std::chrono::steady_clock;
void* makeParent();
void closeParent(void*);
static bool control;
static std::filesystem::path directory;
static void measure(IComponent& c, IAudioProcessor& proc, IEditController& ctl) {
    ProcessSetup setup{kRealtime, kSample32, 64, 48000};
    CHECK(proc.setupProcessing(setup) == kResultOk);
    lattice::Project project;
    project.value.pattern.mode = lattice::Mode::euclidean;
    project.value.pattern.euclidean.length.fill(1);
    project.value.pattern.euclidean.density.fill(1);
    project.value.output = lattice::Output::both;
    if (!control)
        for (int i = 0; i < 6; ++i) {
            auto result = lattice::decode(directory / (std::to_string(i) + ".wav"));
            CHECK(result.sample && result.sample->rate == 96000 &&
                  result.sample->right.size() == 2880000);
            project.samples[i] = result.ref;
        }
    auto bytes = encode(project);
    MemoryStream input(bytes.data(), bytes.size());
    CHECK(c.setState(&input) == kResultOk);
    input.seek(0, 0, nullptr);
    CHECK(ctl.setComponentState(&input) == kResultOk);
    CHECK(c.setActive(true) == kResultOk && proc.setProcessing(true) == kResultOk);
    auto parent = makeParent();
    auto editor = owned(ctl.createView("editor"));
    CHECK(editor && editor->attached(parent, kPlatformTypeNSView) == kResultOk);
    SlowDisk barrier;
    barrier.start(c, 2, 2);
    if (!control) {
        HostMessage m;
        m.setMessageID("lattice.rack");
        auto a = m.getAttributes();
        a->setInt("version", 1);
        a->setInt("generation", 2);
        a->setInt("request", 3);
        a->setInt("slot", 1);
        a->setInt("action", 2);
        CHECK(FUnknownPtr<IConnectionPoint>(&c)->notify(&m) == kResultOk);
    }
    constexpr int warm = 750, calls = 7500;
    struct Row {
        int64_t ns{};
        int on{}, off{};
    };
    std::vector<Row> rows(calls);
    auto audio = std::async(std::launch::async, [&] {
        pthread_set_qos_class_self_np(QOS_CLASS_USER_INTERACTIVE, 0);
        Block b;
        std::array<int, 6> ids{};
        auto start = Clock::now();
        for (int i = 0; i < warm + calls; ++i) {
            int frame = i * 64;
            b.context(timeline::at({}, frame));
            std::this_thread::sleep_until(start +
                                          std::chrono::nanoseconds(1000000000LL * frame / 48000));
            auto t = Clock::now();
            auto result = proc.process(b.data);
            auto ns = std::chrono::duration_cast<std::chrono::nanoseconds>(Clock::now() - t).count();
            CHECK(result == kResultOk);
            Row row{ns};
            int edge = (frame + 2999) / 3000 * 3000;
            CHECK(b.events.getEventCount() == (edge < frame + 64 ? 6 : 0));
            for (int j = 0; j < b.events.getEventCount(); ++j) {
                auto e = b.events.getEventByIndex(j);
                CHECK(e->sampleOffset + frame == edge);
                int note = project.value.slots[j].send.note;
                if (edge % 6000 == 0) {
                    CHECK(e->type == Event::kNoteOnEvent && e->noteOn.pitch == note && !ids[j]);
                    ids[j] = e->noteOn.noteId;
                    ++row.on;
                } else {
                    CHECK(e->type == Event::kNoteOffEvent && e->noteOff.pitch == note &&
                          e->noteOff.noteId == ids[j]);
                    ids[j] = 0;
                    ++row.off;
                }
            }
            if (i >= warm)
                rows[i - warm] = row;
        }
    });
    auto before = receipt.request;
    while (audio.wait_for(std::chrono::milliseconds(0)) != std::future_status::ready)
        CFRunLoopRunInMode(kCFRunLoopDefaultMode, .01, false);
    audio.get();
    auto polls = receipt.request - before;
    editor->removed();
    closeParent(parent);
    proc.setProcessing(false);
    c.setActive(false);
    int on = 0, off = 0, misses = 0;
    int64_t peak = 0;
    std::ofstream out(directory / (control ? "control.csv" : "loaded.csv"));
    out << "call,duration_ns,on,off\n";
    for (int i = 0; i < calls; ++i) {
        auto r = rows[i];
        on += r.on;
        off += r.off;
        peak = std::max(peak, r.ns);
        misses += r.ns * 48000 > 64000000000LL;
        out << i << ',' << r.ns << ',' << r.on << ',' << r.off << '\n';
    }
    std::cout << (control ? "control" : "loaded") << " calls=" << calls << " peak_ns=" << peak
              << " overruns=" << misses << " on=" << on << " off=" << off << " polls=" << polls
              << std::endl;
    CHECK(out.good() && on == 480 && off == 480 && polls > 200 && diskState() == 2);
    CHECK(misses == 0);
}
int main(int argc, char** argv) {
    if (argc < 2)
        return 2;
    directory = std::filesystem::absolute(argv[1]);
    control = argc > 2;
    try {
        visit(measure);
        return 0;
    } catch (const std::exception& e) {
        std::cerr << e.what() << '\n';
        return 1;
    }
}
