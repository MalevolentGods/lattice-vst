#include "Test.h"
#include "core/Pattern.h"
#include <algorithm>
#include <fstream>
#include <sstream>
using namespace lattice;

static void compare(const char* file, bool map) {
    std::ifstream input(file);
    std::string line;
    CHECK(std::getline(input, line));
    int rows = 0;
    while (std::getline(input, line)) {
        std::replace(line.begin(), line.end(), ',', ' ');
        std::istringstream row(line);
        Pattern p;
        if (map) {
            int x, y, d;
            CHECK(row >> x >> y >> d);
            p.map.x = x / 255.;
            p.map.y = y / 255.;
            p.map.density.fill(d / 255.);
        } else {
            p.mode = Mode::euclidean;
            p.euclidean.length = {3, 5, 7};
        }
        int step, expected;
        CHECK(row >> step >> expected);
        CHECK(step == (map ? rows % 32 : rows));
        CHECK(rhythm(p, step) == expected);
        ++rows;
    }
    CHECK(rows == (map ? 672 : 105));
}

void test() {
    compare("fixtures/reference/map.csv", true);
    compare("fixtures/reference/euclidean.csv", false);
    Pattern p;
    CHECK(byteValue(.5) == 128);
    for (int x : {0, 63, 64, 65, 127, 128, 129, 191, 192, 193, 255}) {
        p.map.x = x / 255.;
        p.map.y = (255 - x) / 255.;
        for (int j = 0; j < 32; ++j) {
            int previous = 0;
            for (int d = 0; d <= 255; ++d) {
                p.map.density.fill(d / 255.);
                int mask = rhythm(p, j);
                CHECK((mask & previous) == previous);
                for (int i = 0; i < 3; ++i) {
                    int value = strength(p.map, i, j);
                    bool main = value > 255 - d;
                    CHECK(bool(mask & (1 << i)) == main);
                    CHECK(bool(mask & (8 << i)) == (main && value > 192));
                }
                previous = mask;
            }
        }
    }
    p.mode = Mode::euclidean;
    p.euclidean.length = {1, 32, 32};
    p.euclidean.density.fill(0);
    CHECK(rhythm(p, 31) == 8 && rhythm(p, 32) == 56);
    p.euclidean.density.fill(1);
    CHECK(rhythm(p, 31) == 15 && rhythm(p, -1) == 15);
}
