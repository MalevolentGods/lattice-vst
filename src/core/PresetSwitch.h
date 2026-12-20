#pragma once
#include "core/Scheduler.h"
#include "engine/Exchange.h"

namespace lattice {
class PresetSwitch {
    struct Request {
        Origin origin;
        uint64_t generation{}, id{}, frame{};
        bool baselineOnly{}, late{};
    };
    std::mutex producers;
    std::atomic<unsigned> head{}, tail{}, outstanding{};
    std::array<Request, 16> queue{}, scheduled{};
    unsigned count{};
    Origin pending;

  public:
    bool submit(Origin, uint64_t generation, uint64_t request, uint64_t frame, bool baselineOnly);
    void begin(uint64_t frame, uint64_t generation);
    bool apply(Snapshot&, uint64_t frame, Tick&, bool stopped, bool& switched);
};
} // namespace lattice
