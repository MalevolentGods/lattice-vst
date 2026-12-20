#pragma once
#include "engine/Voices.h"
#include <atomic>
#include <memory>

namespace lattice {
// Only the off-thread owner writes the storage. The audio thread may
// retain an existing pinned handle, but never acquires an unowned entry.
class SamplePool {
  public:
    static constexpr size_t capacity = 24;
    static constexpr uint64_t clear = UINT64_MAX;

  private:
    struct Entry {
        std::unique_ptr<Sample> audio;
        std::atomic<unsigned> pins{};
    };
    std::array<Entry, capacity> slots;
    std::array<std::atomic<uint64_t>, 6> pending{};

  public:
    // Called on the worker once the component has stopped all rendering.
    void shutdown() {
        for (auto& entry : slots)
            entry.audio.reset();
    }
    uint64_t store(std::unique_ptr<Sample> sample) {
        for (size_t i = 0; i < capacity; ++i) {
            if (slots[i].pins.load(std::memory_order_acquire))
                continue;
            slots[i].audio = std::move(sample);
            slots[i].pins.store(1, std::memory_order_release);
            return i + 1;
        }
        return 0;
    }
    const Sample* lookup(uint64_t id) const {
        return id && id <= capacity ? slots[id - 1].audio.get() : nullptr;
    }
    void retain(uint64_t id) {
        if (id && id <= capacity)
            slots[id - 1].pins.fetch_add(1, std::memory_order_relaxed);
    }
    void release(uint64_t id) {
        if (id && id <= capacity)
            slots[id - 1].pins.fetch_sub(1, std::memory_order_release);
    }
    void offer(int slot, uint64_t id) { release(pending[slot].exchange(id)); }
    // Publishers are serialized by the worker mutex. Only take() can win this race.
    void withdrawSample(int slot) {
        auto id = pending[slot].load();
        if (id && id != clear && pending[slot].compare_exchange_strong(id, 0))
            release(id);
    }
    bool staged(int slot) const {
        auto id = pending[slot].load();
        return id && id != clear;
    }
    uint64_t take(int slot) { return pending[slot].exchange(0); }
};
struct Audio {
    void* data{};
    void (*write)(void*, int, Stereo){};
};
} // namespace lattice
