#include "Test.h"
#include "editor/PresetMenu.h"
using namespace lattice;
void test() {
    Performance v;
    CHECK(caption(v, "Init", false) == "Init");
    v.slots[0].mute = true;
    CHECK(caption(v, "Init", false) == "Init");
    v.pattern.map.x = .75;
    CHECK(caption(v, "Init", false) == "Init *");
    v.pattern.map.x = .5;
    CHECK(caption(v, "Init", true).find("pending") != std::string::npos);
    Menu m;
    m.result({Result::confirm, "1"});
    CHECK(m.confirmation == "1");
    m.cancel();
    CHECK(m.confirmation.empty());
    m.result({Result::error, {}});
    CHECK(!m.feedback.empty());
}
