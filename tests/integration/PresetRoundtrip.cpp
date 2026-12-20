#include "Test.h"
#include "media/Snapshot.h"
#include "presets/FactoryBank.h"
#include "state/Library.h"
#include "state/Project.h"
#include <chrono>
#include <fstream>
using namespace lattice;
namespace fs = std::filesystem;
#include "core/Scheduler.h"
#include <cstdlib>
static auto savedTrace(fs::path path) {
    std::ifstream file(path);
    Project song;
    CHECK(parse(std::string(std::istreambuf_iterator<char>(file), {}), song));
    CHECK(song.value.pattern == song.value.origin.baseline);
    Scheduler grid;
    std::vector<std::pair<int, int>> trace;
    for (int i = 0; i < 768000; ++i) {
        auto step = grid.next({true, i == 0, false, i / 24000., 1. / 24000}, song.value.pattern);
        for (int part = 0; part < 6; ++part)
            if (step.mask & (1 << part))
                trace.emplace_back(i, part);
    }
    return trace;
}
void test() {
    auto home = userDirectory();
    CHECK(home.is_absolute() && home.filename() == "Presets" &&
          home.parent_path().filename() == "Lattice");
    if (auto dir = std::getenv("LATTICE_SONG_PAIR")) {
        auto a = savedTrace(fs::path(dir) / "blank.json"), b = savedTrace(fs::path(dir) / "kit.json");
        CHECK(!a.empty() && a == b);
        fprintf(stderr, "%zu identical ordered hits over eight bars\n", a.size());
    }
    std::ifstream bank("../resources/presets/factory.json");
    CHECK(matchesFactory(std::string(std::istreambuf_iterator<char>(bank), {})));
    CHECK(cleanName("   Beats / 1  ") == "Beats / 1");
    for (auto s : {std::string("  "), std::string("x\ty"), std::string(121, 'a'), std::string("\xff")})
        CHECK(cleanName(s).empty());
    for (auto& f : factory) {
        auto bytes = encodePreset(f);
        Preset copy;
        CHECK(parsePreset(bytes, copy) && copy.pattern == f.pattern && copy.name == f.name &&
              copy.description.empty());
        CHECK(bytes.find("sample") == bytes.npos && bytes.find("path") == bytes.npos);
        for (auto bad : {bytes + "x", "{\"slots\":[]," + bytes.substr(1), std::string(65537, 'x')})
            CHECK(!parsePreset(bad, copy));
    }
    fs::path dir =
        fs::temp_directory_path() /
        ("lattice-lib-" + std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    Library lib{dir};
    Preset p{" ../音 ", {}};
    auto a = lib.save(p);
    CHECK(a.result == Result::saved);
    auto file = dir / (hash("../音") + ".lattice.json");
    CHECK(fs::is_regular_file(file));
    p.pattern.seed = 99;
    auto confirm = lib.save(p);
    CHECK(confirm.result == Result::confirm);
    std::string error;
    CHECK(Library{dir}.list(error).at(0).pattern.seed == 42);
    auto other = p;
    other.pattern.seed = 53;
    CHECK(lib.save(other, confirm.revision).result == Result::saved);
    CHECK(lib.save(p, confirm.revision).result == Result::confirm);
    auto next = lib.save(p);
    CHECK(lib.save(p, next.revision).result == Result::saved);
    auto loaded = Library{dir}.list(error).at(0);
    CHECK(loaded.pattern == p.pattern);
    Project song;
    song.value.pattern = loaded.pattern;
    song.value.origin.baseline = loaded.pattern;
    song.value.origin.bank = Bank::user;
    song.name = loaded.name;
    song.samples[4] = SampleRef{"shared.wav", "/tmp/shared.wav", std::string(64, 'a')};
    auto bytes = encode(song);
    std::ofstream(file) << "{}";
    CHECK(lib.list(error).empty() && !error.empty() && lib.save(p).result == Result::error);
    CHECK(Library{file}.save(p).result == Result::error);
    fs::remove_all(dir);
    Project restored;
    CHECK(parse(bytes, restored) && restored == song);
}
