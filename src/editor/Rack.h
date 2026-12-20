#pragma once
#include "engine/Exchange.h"
#include <filesystem>
#include <string>
#include <vector>
namespace lattice {
struct FileList {
    std::filesystem::path folder;
    std::vector<std::filesystem::path> files;
    size_t page{};
    size_t directories{};
    void open(std::filesystem::path);
    int index(double, double) const;
};
bool needsRelink(std::string_view status);
int fileTarget(double, double);
std::array<double, 2> mapPoint(double, double);
struct Lights {
    std::array<double, 6> path{}, onset{};
    Activity previous;
    void update(const Activity&, bool);
};
int dropSlot(double, double);
std::string role(int, Mode);
inline double slotX(int i) {
    return 24 + 350 * (i % 3);
}
inline double slotY(int i) {
    return 426 + 155 * (i / 3);
}
} // namespace lattice
