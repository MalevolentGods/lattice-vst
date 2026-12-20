#pragma once
#include <algorithm>
#include <array>
#include <cstdint>

namespace lattice {
constexpr bool normalized(double value) {
    return value >= 0 && value <= 1;
}
enum class Mode { map, euclidean };
enum class Variation { randomness, swing };
struct Part {
    int index;
    constexpr int main() const { return index + 1; }
    constexpr int companion() const { return index + 4; }
};
inline constexpr Part parts[]{{0}, {1}, {2}};
struct Map {
    double x{.5}, y{.5};
    std::array<double, 3> density{.5, .5, .5};
    Variation variation{};
    double amount{};
    bool operator==(const Map&) const = default;
};
struct Euclidean {
    std::array<int, 3> length{16, 16, 16};
    std::array<double, 3> density{.5, .5, .5};
    bool operator==(const Euclidean&) const = default;
};
struct Pattern {
    Mode mode{};
    Map map;
    Euclidean euclidean;
    uint64_t seed{42};
    bool operator==(const Pattern&) const = default;
    bool valid() const {
        return (mode == Mode::map || mode == Mode::euclidean) &&
               (map.variation == Variation::randomness || map.variation == Variation::swing) &&
               normalized(map.x) && normalized(map.y) && normalized(map.amount) &&
               std::ranges::all_of(map.density, normalized) &&
               std::ranges::all_of(euclidean.density, normalized) &&
               std::ranges::all_of(euclidean.length, [](int n) { return n >= 1 && n <= 32; });
    }
};
int byteValue(double);
int strength(const Map&, int part, int step);
int rhythm(const Pattern&, int64_t step, double latched = 0);
} // namespace lattice
