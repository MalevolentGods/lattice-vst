#include "media/SampleWorker.h"
namespace lattice {
SampleWorker::SampleWorker(Engine& e, Loader load)
    : engine(e), loader(std::move(load)), thread([this] { run(); }) {
}
SampleWorker::~SampleWorker() {
    {
        std::lock_guard lock(mutex);
        closing = true;
    }
    wake.notify_all();
    thread.join();
}
bool SampleWorker::pending() const {
    return std::ranges::any_of(jobs, [](auto& job) { return job.has_value(); });
}
void SampleWorker::wait() {
    std::unique_lock lock(mutex);
    wake.wait(lock, [&] { return !working && !pending() && !restoreJob.valid(); });
}
std::string SampleWorker::error(int i) {
    std::lock_guard lock(mutex);
    return errors.at(i);
}
void SampleWorker::clear(int i) {
    if (i < 0 || i >= 6)
        return;
    std::lock_guard lock(mutex);
    if (engine.restoring() || recalling)
        return;
    ++epochs[i];
    loading[i] = false;
    jobs[i].reset();
    errors[i].clear();
    engine.pool.offer(i, SamplePool::clear);
    wake.notify_all();
}
bool SampleWorker::drop(int i, const std::vector<std::string>& paths) {
    if (i < 0 || i >= 6)
        return false;
    std::lock_guard lock(mutex);
    if (engine.restoring() || recalling)
        return false;
    if (paths.size() != 1 || paths[0].empty()) {
        errors[i] = "Drop one local file";
        return false;
    }
    engine.pool.withdrawSample(i);
    uint64_t generation{};
    engine.coordinator.editor([&](auto& s) { generation = s.generation; });
    loading[i] = true;
    jobs[i] = Job{++epochs[i], generation, paths[0]};
    errors[i].clear();
    wake.notify_one();
    return true;
}
void SampleWorker::run() {
    std::unique_lock lock(mutex);
    int slot = 5;
    while (true) {
        wake.wait(lock, [&] { return closing || pending() || restoreJob.valid(); });
        if (closing) {
            engine.pool.shutdown();
            return;
        }
        if (restoreJob.valid()) {
            auto restore = std::move(restoreJob);
            working = true;
            lock.unlock();
            restore();
            lock.lock();
            working = false;
            wake.notify_all();
            continue;
        }
        do {
            slot = (slot + 1) % 6;
        } while (!jobs[slot]);
        Job job = std::move(*jobs[slot]);
        jobs[slot].reset();
        working = true;
        lock.unlock();
        Loaded result;
        try {
            result = loader(nativePath(job.path));
        } catch (const std::exception& e) {
            result.error = e.what();
        }
        lock.lock();
        complete(slot, job, std::move(result));
        working = false;
        wake.notify_all();
    }
}
SampleWorker::State SampleWorker::state(bool save) {
    std::lock_guard lock(mutex);
    State state{};
    auto copy = [&](auto& snapshot) { state.snapshot = snapshot; };
    if (save)
        engine.coordinator.save(copy);
    else
        engine.coordinator.editor(copy);
    state.errors = errors;
    state.name = state.snapshot.value.origin.name.data();
    for (int i = 0; i < 6; ++i) {
        auto id = state.snapshot.value.slots[i].sample;
        if (id)
            state.slots[i] = metadata.at(id);
        else
            state.slots[i].status = "Empty";
        if (!state.slots[i].proposed.sha256.empty())
            state.slots[i].status = "Changed";
        if (loading[i] || engine.pool.staged(i))
            state.slots[i].status = "Loading";
    }
    return state;
}
} // namespace lattice
