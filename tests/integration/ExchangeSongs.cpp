#include "Test.h"
#include "fixtures/Timeline.h"
#include "media/SampleWorker.h"
#include "media/Snapshot.h"
#include <cstdlib>
#include <fstream>
#include <sstream>
using namespace lattice;
namespace fs = std::filesystem;

static std::string render(Engine& e) {
    std::ostringstream trace;
    auto output = Writer{&trace, [](void* ptr, Note n) {
                             *static_cast<std::ostringstream*>(ptr)
                                 << n.offset << ',' << n.on << ',' << n.pitch << ',' << n.channel << ','
                                 << n.velocity << '\n';
                             return true;
                         }};
    for (auto span : timeline::passage) {
        trace << span.frame << '\n';
        e.process(span.context, span.frames, {}, output);
    }
    for (int i = 0; i < 6; ++i)
        CHECK(e.activity.starts[i] > 0 && e.activity.starts[i] == e.activity.paths[i]);
    e.process({.playing = false}, 1, {}, output);
    return trace.str();
}
static std::string read(const fs::path& p) {
    std::ifstream f(p, std::ios::binary);
    CHECK(f.good());
    return std::string(std::istreambuf_iterator<char>(f), {});
}
void test() {
    auto root = fs::path(FIXTURES);
    Project p;
    p.value.pattern.map.amount = 1;
    p.value.output = Output::both;
    p.value.assignments[0] = {11, 3, 7};
    p.value.assignments[1] = {22, 10, 119};
    int i = 0;
    for (auto name :
         {"1-int.wav", "2-float.wav", "1-tone.flac", "2-vbr.mp3", "1-tone.m4a", "2-tone.aac"}) {
        p.samples[i] = decode(root / name).ref;
        p.value.slots[i].send.channel = i + 1;
        p.value.slots[i].level = .4 + i * .1;
        ++i;
    }
    Engine engine;
    engine.prepare(48000);
    SampleWorker worker(engine);
    CHECK(worker.restore(p, false));
    auto expected = render(engine);
    CHECK(encode(worker.project()) == encode(p));
    if (auto dest = std::getenv("LATTICE_EXCHANGE_OUT")) {
        fs::create_directories(dest);
        std::ofstream(fs::path(dest) / "song.json", std::ios::binary) << encode(worker.project());
        std::ofstream(fs::path(dest) / "trace.csv", std::ios::binary) << expected;
    }
    auto incoming = p;
    if (auto source = std::getenv("LATTICE_EXCHANGE_IN")) {
        CHECK(parse(read(fs::path(source) / "song.json"), incoming));
        CHECK(expected == read(fs::path(source) / "trace.csv"));
    } else
        for (auto& ref : incoming.samples)
            ref->path += ".absent";
    CHECK(worker.restore(incoming, false));
    for (int j = 0; j < 6; ++j) {
        CHECK(worker.state().slots[j].status == "Missing");
        CHECK(worker.relink(j, p.samples[j]->path));
    }
    worker.wait();
    engine.process({.playing = false}, 0, {}, {});
    CHECK(encode(worker.project()) == encode(p));
    CHECK(render(engine) == expected);
    fprintf(stderr, "Matched %s for six slots\n", hash(expected).c_str());
}
