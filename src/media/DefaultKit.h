#pragma once
#include <array>
#include <cstdint>
#include <span>
#include <string_view>

namespace lattice {
struct KitSample {
    std::string_view name, path;
    std::span<const uint8_t> bytes;
};
extern const std::array<KitSample, 6> defaultKit;
} // namespace lattice
