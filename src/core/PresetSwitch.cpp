#include "core/PresetSwitch.h"
namespace lattice {
bool PresetSwitch::submit(Origin origin, uint64_t gen, uint64_t id, uint64_t at, bool save) {
    std::lock_guard lock(producers);
    if (!id || !gen || !origin.baseline.valid() || outstanding.load() >= queue.size())
        return false;
    auto pos = head.load();
    outstanding.fetch_add(1);
    queue[pos % queue.size()] = {origin, gen, id, at, save};
    head.store(pos + 1, std::memory_order_release);
    return true;
}
void PresetSwitch::begin(uint64_t frame, uint64_t gen) {
    // Capture the admission cut once. Timed commands may arrive out of order.
    auto end = head.load(std::memory_order_acquire);
    unsigned next = 0;
    for (unsigned i = 0; i < count; ++i)
        if (scheduled[i].generation == gen)
            scheduled[next++] = scheduled[i];
        else
            outstanding.fetch_sub(1);
    count = next;
    for (auto pos = tail.load(); pos != end; ++pos) {
        auto r = queue[pos % queue.size()];
        if (r.generation != gen) {
            outstanding.fetch_sub(1);
            continue;
        }
        r.late = r.frame < frame;
        if (r.late || r.frame == UINT64_MAX)
            r.frame = frame;
        unsigned slot = count++;
        while (slot && scheduled[slot - 1].frame > r.frame) {
            scheduled[slot] = scheduled[slot - 1];
            --slot;
        }
        scheduled[slot] = r;
    }
    tail.store(end);
}
bool PresetSwitch::apply(Snapshot& s, uint64_t frame, Tick& tick, bool stopped, bool& switched) {
    bool changed = false;
    while (count && scheduled[0].frame <= frame) {
        const auto r = scheduled[0];
        for (unsigned i = 1; i < count; ++i)
            scheduled[i - 1] = scheduled[i];
        --count;
        outstanding.fetch_sub(1);
        changed = true;
        if (r.baselineOnly) {
            s.value.origin = r.origin;
            continue;
        }
        s.accepted = s.pendingPreset = r.id;
        s.acceptedAt = frame;
        s.late = r.late;
        pending = r.origin;
        s.pendingName = pending.name;
    }
    if (!s.pendingPreset || (!stopped && !incoming(tick, pending.baseline)))
        return changed;
    s.switched = s.pendingPreset;
    s.switchedAt = frame;
    s.pendingPreset = 0;
    s.pendingName = {};
    s.value.origin = pending;
    s.value.pattern = pending.baseline;
    switched = true;
    return true;
}
} // namespace lattice
