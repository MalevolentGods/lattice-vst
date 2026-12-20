#include "editor/Layout.h"
#include <cmath>
#include <numbers>
namespace lattice {
bool Layout::resize(double z, double dpi, const std::function<bool(int, int)>& apply) {
    if (!(dpi >= .5 && dpi <= 8) || (z != 1 && z != 1.25 && z != 1.5))
        return false;
    if (!apply(int(std::round(1080 * z * dpi)), int(std::round(760 * z * dpi))))
        return false;
    scale = z;
    display = dpi;
    return true;
}
int Layout::slot(double x, double y) const {
    return dropSlot(x / (scale * display), y / (scale * display));
}
std::vector<Target> controls(Mode mode) {
    bool map = mode == Mode::map;
    std::vector<Target> targets{{1, 950, 24, 106, 36}, {10, 37, 94, 151, 32}};
    if (map)
        targets.insert(targets.end(), {{11, 32, 130, 164, 78},
                                       {12, 32, 210, 164, 88},
                                       {13, 883, 133, 157, 33},
                                       {14, 883, 175, 157, 118}});
    else
        for (int i = 0; i < 3; ++i)
            targets.push_back({40 + i, 32, 130. + i * 57, 164, 56});
    for (int i = 0; i < 3; ++i)
        targets.push_back({(map ? 20 : 30) + i, slotX(i), 324, 332, 89});
    for (int i = 0; i < 6; ++i) {
        targets.push_back({51 + i, slotX(i) + 214, slotY(i) + 76, 106, 48});
        targets.push_back({61 + i, slotX(i) + 154, slotY(i) + 76, 55, 48});
    }
    return targets;
}
std::string parameterName(int id) {
    for (auto& p : parameters)
        if (int(p.id) == id)
            return std::string(p.name);
    return {};
}
int conflict(const Performance& v, Assignment a) {
    for (auto b : v.assignments)
        if (b.target != a.target && b.channel == a.channel && b.cc == a.cc)
            return b.target;
    return 0;
}
// Every pair meets twice. The downward slope passes behind the rising mesh.
double strand(int part, double x) {
    return 197 + 62 * std::sin(2 * std::numbers::pi * ((x - 247) / 407 + (part - 1) / 3.));
}
double endpoint(int i) {
    return 119 + (i % 3) * 62 + (i / 3) * 30;
}
bool under(int part, double x) {
    if (strand(part, x + 1) < strand(part, x))
        return false;
    for (int j = 0; j < 3; ++j)
        if (part != j && std::abs(strand(part, x) - strand(j, x)) < 17)
            return true;
    return false;
}
int selectStrand(double x, double y, const Pattern& p) {
    if (p.mode == Mode::map && std::hypot(x - 242 - 584 * p.map.x, y - 283 + 172 * p.map.y) < 16)
        return -1;
    if (x < 240 || x > 830)
        return -1;
    for (int i = 0; i < 6; ++i) {
        int k = i % 3;
        double center = strand(k, std::min(x, 654.));
        if (x <= 654 && under(k, x))
            continue;
        double t = std::clamp((x - 654) / 140., 0., 1.);
        if (std::abs(y - std::lerp(center, endpoint(i), t * t * (3 - 2 * t))) < 11)
            return k;
    }
    return -1;
}
} // namespace lattice
