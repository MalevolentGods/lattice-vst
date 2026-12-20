#include "Test.h"
#include "editor/Entry.h"
#include "editor/Layout.h"
#include <cmath>
#include <set>
using namespace lattice;
void test() {
    CHECK(entryValue(".5") == .5 && entryValue("75.125") == 75.125);
    CHECK(entryValue("100.") == 100 && entryValue("0") == 0 && entryValue("32") == 32);
    for (auto invalid : {"", ".", "1.2.3", "1,2", "12a", "12345678"})
        CHECK(!entryValue(invalid));

    Layout layout;
    for (double zoom : {1., 1.25, 1.5})
        for (double dpi : {1., 1.5, 2.}) {
            CHECK(layout.resize(zoom, dpi, [&](int w, int h) {
                return w == 1080 * zoom * dpi && h == 760 * zoom * dpi;
            }));
            CHECK(!layout.resize(1, 1, [](int, int) { return false; }) && layout.scale == zoom &&
                  layout.display == dpi);
            for (int i = 0; i < 6; ++i) {
                CHECK(layout.slot((slotX(i) + 24) * zoom * dpi, (slotY(i) + 44) * zoom * dpi) == i);
                CHECK(layout.slot((slotX(i) + 338) * zoom * dpi, (slotY(i) + 44) * zoom * dpi) == -1);
            }
        }
    std::set<int> ids;
    for (auto mode : {Mode::map, Mode::euclidean})
        for (auto r : controls(mode)) {
            CHECK(r.w >= 28 && r.h >= 28 && r.x >= 0 && r.y >= 0 && r.x + r.w <= 1080 &&
                  r.y + r.h <= 760);
            CHECK(!parameterName(r.id).empty() && parameterName(r.id).size() * 8 < 220);
            ids.insert(r.id);
        }
    CHECK(ids.size() == std::size(parameters));
    Pattern p;
    for (int i = 0; i < 6; ++i) {
        const int split = splitX(i % 3);
        // A shared tangent keeps the two branches from forming a corner.
        const double incoming = strand(i, split) - strand(i, split - 1);
        const double outgoing = strand(i, split + 1) - strand(i, split);
        CHECK(std::abs(incoming - outgoing) < .03);
        CHECK(strand(i, 800) == endpoint(i));
        if (i % 3 != 0)
            for (int x = split; x < 800; ++x)
                CHECK(strand(i, x + 1) < strand(i, x));
        CHECK(endpoint(i) > 104 && endpoint(i) < 289);
        CHECK(selectStrand(808, endpoint(i), p) == i % 3);
        CHECK(selectStrand(808, endpoint(i), Pattern{Mode::euclidean}) == i % 3);
    }
    CHECK(selectStrand(698, 217, p) == 1);
    CHECK(selectStrand(698, 192, p) == -1);
    CHECK(selectStrand(648, 284, p) == 2);
    CHECK(selectStrand(648, 254, p) == -1);
    CHECK(selectStrand(534, 197, p) < 0);
    for (int part = 0; part < 3; ++part) {
        int gaps = 0;
        for (int x = 248; x < splitX(part); ++x) {
            if (under(part, x))
                CHECK(selectStrand(x, strand(part, x), p) != part);
            if (under(part, x) && !under(part, x - 1))
                ++gaps;
        }
        CHECK(gaps == 2);
        auto y = strand(part, 250);
        CHECK(selectStrand(250, y, p) == part);
    }
}
