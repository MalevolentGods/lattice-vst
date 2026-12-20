#include "media/SampleWorker.h"
namespace lattice {
bool SampleWorker::relink(int i, std::string path) {
    std::lock_guard lock(mutex);
    if (path.empty() || path.find('\0') != path.npos)
        return false;
    return recover(i, std::move(path), false, {});
}
bool SampleWorker::approve(int i, std::string expected) {
    std::lock_guard lock(mutex);
    return recover(i, {}, true, expected);
}
bool SampleWorker::recover(int i, std::string path, bool approve, const std::string& expected) {
    if (i < 0 || i >= 6 || closing || recalling || engine.restoring() || engine.pool.staged(i))
        return false;
    Snapshot s;
    engine.coordinator.editor([&](auto& x) { s = x; });
    auto handle = s.value.slots[i].sample;
    if (!handle)
        return false;
    auto& info = metadata.at(handle);
    std::string confirmed;
    if (approve) {
        if (loading[i] || info.proposed.sha256.empty() ||
            (!expected.empty() && info.proposed.sha256 != expected))
            return false;
        path = info.proposed.path;
        confirmed = info.proposed.sha256;
    }
    info.proposed = {};
    jobs[i] = Job{++epochs[i], s.generation, std::move(path), handle, std::move(confirmed)};
    loading[i] = true;
    errors[i].clear();
    wake.notify_one();
    return true;
}
void SampleWorker::cancel(int i) {
    std::lock_guard lock(mutex);
    if (i < 0 || i >= 6 || recalling || engine.restoring())
        return;
    engine.pool.withdrawSample(i);
    ++epochs[i];
    loading[i] = false;
    jobs[i].reset();
    errors[i].clear();
    engine.coordinator.editor([&](auto& s) {
        if (auto h = s.value.slots[i].sample)
            metadata.at(h).proposed = {};
    });
    wake.notify_all();
}
void SampleWorker::complete(int i, const Job& job, Loaded result) {
    Snapshot current;
    engine.coordinator.editor([&](auto& s) { current = s; });
    if (closing || epochs[i] != job.epoch)
        return;
    loading[i] = false;
    if (current.generation != job.generation)
        return;
    if (!result.sample) {
        errors[i] = result.error.empty() ? "Unreadable file" : result.error;
        return;
    }
    if (job.handle) {
        if (current.value.slots[i].sample != job.handle)
            return;
        auto& previous = metadata.at(job.handle);
        if (result.ref.sha256 != previous.ref.sha256 && result.ref.sha256 != job.confirmed) {
            previous.proposed = result.ref;
            if (!job.confirmed.empty())
                errors[i] = "File changed again. Review before accepting.";
            return;
        }
    }
    if (auto id = engine.pool.store(std::move(result.sample))) {
        metadata[id] = {std::move(result.ref), "Ready"};
        engine.pool.offer(i, id);
    } else
        errors[i] = "Sample storage busy. Try again";
}
} // namespace lattice
