#include "vst3/Identity.h"
#include "Test.h"
#include <set>

void test() {
    using namespace lattice;
    CHECK(processorId != controllerId);
    CHECK(processorId[0] == 0x62E05E05 && controllerId[0] == 0x2DF08D8A);
    std::set<uint32_t> ids;
    for (auto p : parameters) {
        CHECK(ids.insert(p.id).second && !p.name.empty());
        CHECK(p.flags() == (p.id == 1 ? 65537 : 1));
        if (p.id != 1) {
            CHECK(p.proxy() == p.id + 1000 && p.flags(true) == 0);
            CHECK(ids.insert(p.proxy()).second);
        }
    }
    CHECK(ids.size() == 53);
}
