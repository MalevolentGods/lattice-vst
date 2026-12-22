#pragma once
#include <chrono>
#include <cmath>

namespace lattice {
// A fresh poll can still predate delivery of performEdit to the audio thread.
class MapAxisEdit {
    using Clock = std::chrono::steady_clock;
    Clock::time_point until{};
    bool dragging{};

  public:
    void begin() { dragging = true; }
    void release(Clock::time_point now = Clock::now()) {
        if (dragging)
            until = now + std::chrono::milliseconds(150);
        dragging = false;
    }
    double reconcile(double local, double incoming, Clock::time_point now = Clock::now()) {
        if (dragging)
            return local;
        // Follow automation again on the first echo, or on timeout if the host overrides the edit.
        if (now < until && std::abs(incoming - local) > 1e-6)
            return local;
        until = {};
        return incoming;
    }
};
} // namespace lattice
