#pragma once
#include <array>
#include <cstdint>
#include <string_view>

namespace lattice {
using ClassId = std::array<uint32_t, 4>;
inline constexpr ClassId processorId{0x62E05E05, 0xD9DA4959, 0xA3BD20FA, 0x6F7A36D7};
inline constexpr ClassId controllerId{0x2DF08D8A, 0x1B0649B4, 0x92CBE2C2, 0x94498AEA};

struct Parameter {
    uint32_t id;
    std::string_view name;
    int steps = 0;
    bool bypass = false;
    constexpr uint32_t proxy() const { return bypass ? 0 : 1000 + id; }
    constexpr int flags(bool midi = false) const { return midi ? 0 : 1 | (bypass ? 1 << 16 : 0); }
};

inline constexpr Parameter parameters[] = {{1, "Bypass", 1, true},
                                           {10, "Rhythm mode", 1},
                                           {11, "Map X"},
                                           {12, "Map Y"},
                                           {13, "Variation", 1},
                                           {14, "Variation amount"},
                                           {20, "Map Kick density"},
                                           {21, "Map Snare density"},
                                           {22, "Map Hat density"},
                                           {30, "Euclidean Kick density"},
                                           {31, "Euclidean Snare density"},
                                           {32, "Euclidean Hat density"},
                                           {40, "Kick length", 31},
                                           {41, "Snare length", 31},
                                           {42, "Hat length", 31},
                                           {51, "Slot 1 level"},
                                           {52, "Slot 2 level"},
                                           {53, "Slot 3 level"},
                                           {54, "Slot 4 level"},
                                           {55, "Slot 5 level"},
                                           {56, "Slot 6 level"},
                                           {61, "Slot 1 mute", 1},
                                           {62, "Slot 2 mute", 1},
                                           {63, "Slot 3 mute", 1},
                                           {64, "Slot 4 mute", 1},
                                           {65, "Slot 5 mute", 1},
                                           {66, "Slot 6 mute", 1}};
} // namespace lattice
