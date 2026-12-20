#include "Test.h"
#include "media/SampleWorker.h"
#include "media/Snapshot.h"
#include <fstream>
using namespace lattice;
namespace fs = std::filesystem;
void test() {
    fs::path root = FIXTURES;
    fs::path dir = fs::temp_directory_path() /
                   ("lattice-relink-" +
                    std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    fs::create_directories(dir);
    auto file = dir / nativePath("音.wav");
    fs::copy_file(root / "1-int.wav", file);
    Project project;
    auto original = decode(file).ref;
    project.samples[0] = original;
    project.samples[1] = decode(root / "2-float.wav").ref;
    project.value.output = Output::both;
    project.value.assignments[0] = {20, 1, 5};
    Engine e;
    e.prepare(48000);
    SampleWorker w(e);
    fs::rename(file, dir / "moved.wav");
    CHECK(w.restore(project, false));
    auto state = w.state();
    auto other = state.snapshot.value.slots[1];
    CHECK(state.slots[0].status == "Missing" && !w.approve(0));
    auto hit = [&](bool audible) {
        int kick = 0;
        auto n = e.restoring() ? 0 : e.activity.starts[0];
        e.process({}, 64, {}, {&kick, [](void* obj, Note n) {
                                   if (n.on && n.pitch == 36)
                                       ++*static_cast<int*>(obj);
                                   return true;
                               }});
        CHECK(kick == 1 && e.activity.starts[0] == n + audible);
    };
    hit(false);
    CHECK(w.relink(0, utf8(dir / "moved.wav")));
    w.wait();
    CHECK(e.pool.staged(0));
    w.cancel(0);
    hit(false);
    CHECK(w.state().slots[0].status == "Missing");
    CHECK(w.relink(0, utf8(dir / "moved.wav")));
    w.wait();
    CHECK(w.project().samples[0] == original);
    hit(true);
    CHECK(w.project().samples[0]->path == utf8(dir / "moved.wav"));
    CHECK(w.state().snapshot.value.slots[1] == other &&
          w.project().value.assignments == project.value.assignments);
    fs::copy_file(root / "2-int.wav", file);
    CHECK(w.restore(project, false));
    CHECK(w.state().slots[0].status == "Changed" && w.state().slots[0].proposed.name == original.name);
    hit(false);
    fs::copy_file(root / "1-tone.flac", file, fs::copy_options::overwrite_existing);
    CHECK(w.approve(0));
    w.wait();
    hit(false);
    CHECK(w.project().samples[0] == original &&
          w.state().slots[0].proposed.sha256 == decode(file).ref.sha256);
    w.cancel(0);
    CHECK(!w.approve(0) && w.project().samples[0] == original);
    CHECK(w.relink(0, utf8(root / "broken.wav")));
    w.wait();
    hit(false);
    CHECK(!w.error(0).empty() && !w.approve(0));
    CHECK(w.relink(0, utf8(file)));
    w.wait();
    hit(false);
    CHECK(w.approve(0));
    w.wait();
    CHECK(e.pool.staged(0));
    w.cancel(0);
    hit(false);
    CHECK(w.project().samples[0] == original);
    CHECK(w.relink(0, utf8(file)));
    w.wait();
    CHECK(w.approve(0));
    w.wait();
    hit(true);
    auto saved = w.project();
    CHECK(saved.samples[0] == decode(file).ref && w.restore(saved, false));
    hit(true);
    CHECK(w.relink(0, utf8(dir / "moved.wav")));
    w.wait();
    CHECK(w.restore(project, true));
    hit(false);
    CHECK(!w.approve(1));
    CHECK(w.state().slots[0].proposed.sha256 == decode(file).ref.sha256);
    // A metadata-only change still requires explicit confirmation.
    fs::copy_file(dir / "moved.wav", file, fs::copy_options::overwrite_existing);
    {
        std::fstream riff(file, std::ios::in | std::ios::out | std::ios::binary);
        riff.seekp(0, std::ios::end);
        riff.write("LIST\x10\0\0\0INFOINAM\4\0\0\0kit\0", 24);
        uint32_t length = uint32_t(riff.tellp()) - 8;
        riff.seekp(4);
        riff.write(reinterpret_cast<const char*>(&length), 4);
        CHECK(riff.good());
    }
    auto tagged = decode(file);
    CHECK(tagged.sample && tagged.sample->left == decode(dir / "moved.wav").sample->left);
    CHECK(tagged.ref.sha256 != original.sha256 && w.restore(project, false));
    CHECK(w.state().slots[0].status == "Changed" && w.approve(0));
    w.wait();
    hit(true);
    CHECK(w.project().samples[0] == tagged.ref);
    for (auto fileName : {"1-tone.aac", "2-tone.m4a"}) {
        auto unsupported = root / fileName;
        auto before = w.project().samples[0];
        CHECK(w.drop(0, {utf8(unsupported)}));
        w.wait();
        hit(true);
        CHECK(!w.error(0).empty() && w.project().samples[0] == before);

        project.samples[0] = decode(unsupported).ref;
        CHECK(w.restore(project, false));
        hit(false);
        CHECK(w.drop(0, {utf8(root / "1-tone.flac")}));
        w.wait();
        hit(true);
        CHECK(w.project().samples[0]->name == "1-tone.flac");
    }
    fs::remove_all(dir);
}
