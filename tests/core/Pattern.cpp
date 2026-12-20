#include "core/Pattern.h"
#include "Test.h"
using namespace lattice;
void test() {
    Pattern p;
    CHECK(p.valid() && p.mode == Mode::map && p.seed == 42);
    CHECK(p.map.x == .5 && p.map.y == .5 && p.map.amount == 0 &&
          p.map.variation == Variation::randomness);
    CHECK(p.euclidean.density == std::array{.5, .5, .5});
    CHECK(p.euclidean.length == std::array{16, 16, 16});
    p.euclidean.length[0] = 0;
    CHECK(!p.valid());
    p.euclidean.length[0] = 33;
    CHECK(!p.valid());
}
