#pragma once
#include "editor/Rack.h"
#include <functional>
namespace lattice {
inline std::pair<int, int> sendTarget(bool open, double x, double y) {
    if (!open || x < 441 || x >= 1021 || y < 147 || y >= 393)
        return {-1, -1};
    int row = int(y - 147) / 41, field = int(x - 441) / 145;
    if (y - 147 - row * 41 >= 34 || x - 441 - field * 145 >= 130)
        return {-1, -1};
    return {row, field};
}
struct Layout {
    double scale = 1, display = 1;
    bool resize(double, double, const std::function<bool(int, int)>&);
    int slot(double, double) const;
};
struct Target {
    int id;
    double x, y, w, h;
};
std::vector<Target> controls(Mode);
std::string parameterName(int);
int conflict(const Performance&, Assignment);
int cycle(double, int);
int splitX(int part);
double strand(int slot, double x);
double endpoint(int);
bool under(int, double);
int selectStrand(double, double, const Pattern&);
} // namespace lattice
