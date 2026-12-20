#pragma once
#include "engine/Performance.h"
#include <string>
namespace lattice {
struct Preset {
    std::string name;
    Pattern pattern;
    std::string description;
    bool operator==(const Preset&) const = default;
};
} // namespace lattice
