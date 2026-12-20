#pragma once
#include "engine/Performance.h"
#include "media/SampleRef.h"
#include <optional>
namespace lattice {
struct Project {
    Performance value;
    std::array<std::optional<SampleRef>, 6> samples;
    std::string name = "Init";
    bool operator==(const Project&) const = default;
};
constexpr size_t maxProject = 2 * 1024 * 1024;
std::string encode(const Project&);
bool parse(std::string_view, Project&);
} // namespace lattice
