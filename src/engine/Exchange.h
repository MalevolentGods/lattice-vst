#pragma once
#include "engine/Performance.h"
#include <atomic>
#include <mutex>
#include <utility>

namespace lattice {
static_assert(std::atomic<uint64_t>::is_always_lock_free);
static_assert(std::atomic<unsigned>::is_always_lock_free);
struct Snapshot {
    Performance value;
    uint64_t sequence{}, generation{1}, ack{}, effective{};
    uint64_t accepted{}, acceptedAt{}, switched{}, switchedAt{}, pendingPreset{};
    bool late{};
    std::array<char, 121> pendingName{};
};
struct Activity {
    std::array<uint64_t, 6> paths{}, starts{};
    double q{};
    bool playing{}, timingError{}, backpressure{}, inputLimit{}, invalidInput{};
};

// The publisher and serialized reader each own a private slot. Only the
// middle slot changes hands. A reader holding its slot cannot stall audio.
template <class T> class Exchange {
    static constexpr unsigned dirty = 4;
    std::array<T, 3> slots{};
    unsigned writer = 0, reader = 1;
    std::atomic<unsigned> middle{2};
    std::mutex readers;

  public:
    void publish(const T& value) {
        slots[writer] = value;
        writer = middle.exchange(writer | dirty, std::memory_order_acq_rel) & ~dirty;
    }
    template <class F> void read(F f) {
        std::lock_guard lock(readers);
        if (middle.load(std::memory_order_acquire) & dirty)
            reader = middle.exchange(reader, std::memory_order_acq_rel) & ~dirty;
        f(std::as_const(slots[reader]));
    }
};

class Coordinator {
    struct Command {
        Performance value;
        uint64_t generation{}, request{};
        bool routingOnly{};
    };
    std::array<Command, 16> queue{};
    std::atomic<unsigned> head{}, tail{};
    std::mutex producers;
    Exchange<Snapshot> saves, view;
    std::atomic<uint64_t> published{}, generation{1};

  public:
    Snapshot current; // Single publisher only. Other threads use save/editor.
    Exchange<Activity> activity;
    bool submit(const Performance&, uint64_t, uint64_t, bool routingOnly = false);
    void consume(uint64_t frame = 0);
    void commit();
    void install(const Performance&);
    bool inactive(const Performance&);
    template <class F> void save(F f) {
        auto lower = published.load(std::memory_order_acquire);
        saves.read([&](const Snapshot& s) {
            if (s.sequence < lower)
                std::terminate(); // ownership invariant
            f(s);
        });
    }
    template <class F> void editor(F f) { view.read(f); }
};
} // namespace lattice
