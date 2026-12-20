#include "Test.h"
#include "media/Snapshot.h"
#include <fstream>
using namespace lattice;
void test() {
    FileSnapshot s(std::filesystem::path(FIXTURES) / "limit.wav");
    CHECK(s.ref.name == "limit.wav" && s.ref.sha256.size() == 64);
    uint8_t data[8]{};
    CHECK(s.seek(&s, 0, SEEK_END) == 2880044);
    CHECK(s.seek(&s, -2880045, SEEK_CUR) < 0);
    CHECK(s.seek(&s, 0, SEEK_SET) == 0);
    CHECK(s.read(&s, data, 4) == 4 && std::string_view((char*)data, 4) == "RIFF");
    CHECK(hash("abc") == "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad");
}
