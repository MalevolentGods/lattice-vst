#include "engine/Performance.h"
#include "Test.h"
using namespace lattice;
void test() {
    Performance p;
    CHECK(p.valid());
    p.assignments[0] = {20, 10, 4};
    p.assignments[1] = {21, 10, 4};
    CHECK(!p.valid());
    p.assignments[1] = {20, 10, 3};
    CHECK(!p.valid());
    p.assignments[1] = {21, 10, 3};
    CHECK(p.valid());
    p.slots[5].send.channel = 17;
    CHECK(!p.valid());
}
