#include "engine/Exchange.h"

namespace lattice {
bool Coordinator::submit(const Performance& v, uint64_t gen, uint64_t request, bool routingOnly) {
    std::lock_guard lock(producers);
    if (!v.valid() || gen != generation.load() || !request)
        return false;
    auto pos = head.load(std::memory_order_relaxed);
    if (pos - tail.load(std::memory_order_acquire) >= queue.size())
        return false;
    queue[pos % queue.size()] = {v, gen, request, routingOnly};
    head.store(pos + 1, std::memory_order_release);
    return true;
}
void Coordinator::consume(uint64_t frame) {
    auto pos = tail.load(std::memory_order_relaxed);
    const auto end = head.load(std::memory_order_acquire);
    for (; pos != end; ++pos) {
        auto& command = queue[pos % queue.size()];
        if (command.generation != current.generation || command.request <= current.ack)
            continue;
        if (command.routingOnly) {
            current.value.output = command.value.output;
            current.value.assignments = command.value.assignments;
            for (int i = 0; i < 6; ++i)
                current.value.slots[i].send = command.value.slots[i].send;
        } else
            current.value = command.value;
        current.ack = command.request;
        current.effective = frame;
        commit();
    }
    tail.store(pos, std::memory_order_release);
}
void Coordinator::commit() {
    ++current.sequence;
    saves.publish(current);
    published.store(current.sequence, std::memory_order_release);
    view.publish(current);
}
bool Coordinator::inactive(const Performance& v) {
    std::lock_guard lock(producers);
    if (!v.valid())
        return false;
    install(v);
    return true;
}
void Coordinator::install(const Performance& v) {
    current.value = v;
    current.ack = current.accepted = current.acceptedAt = current.pendingPreset = 0;
    current.switched = current.switchedAt = 0;
    current.late = false;
    current.pendingName = {};
    generation.store(++current.generation);
    tail.store(head.load());
    commit();
}
} // namespace lattice
