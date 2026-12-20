#pragma once
#include "engine/Performance.h"
#include <vector>

namespace lattice {
struct Sample {
    int rate{};
    std::vector<float> left, right;
};
struct Stereo {
    double left{}, right{};
};
class SamplePool;
class Voices {
    struct Voice {
        uint64_t handle{};
        double position{};
        int slot{}, fade{};
        Stereo last{}, tail{};
    };
    std::array<Voice, 7> playing{};
    using Kernel = std::array<double, 16>;
    std::vector<Kernel> kernels;
    double rate{48000};
    void stop(Voice&, SamplePool&);
    Stereo render(Voice&, SamplePool&, double);

  public:
    void prepare(double);
    void stopAll(SamplePool&);
    Stereo mix(const Performance&, SamplePool&, int, int, std::array<uint64_t, 6>&);
};
} // namespace lattice
