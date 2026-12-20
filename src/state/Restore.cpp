#include "media/SampleWorker.h"

namespace lattice {
Project SampleWorker::project() {
    auto saved = state(true);
    Project project;
    project.name = saved.name;
    project.value = saved.snapshot.value;
    for (int i = 0; i < 6; ++i)
        if (project.value.slots[i].sample)
            project.samples[i] = saved.slots[i].ref;
    return project;
}
bool SampleWorker::restore(Project project, bool live) {
    std::unique_lock lock(mutex);
    if (engine.restoring() || recalling)
        return false;
    for (int i = 0; i < 6; ++i) {
        ++epochs[i];
        jobs[i].reset();
        loading[i] = false;
        engine.pool.offer(i, 0);
    }
    restoreJob = std::packaged_task<bool()>([this, project = std::move(project), live]() mutable {
        std::array<Loaded, 6> loaded;
        std::array<Info, 6> info;
        for (int i = 0; i < 6; ++i) {
            if (!project.samples[i])
                continue;
            auto& ref = *project.samples[i];
            auto path = nativePath(ref.path);
            auto& item = loaded[i];
            item = loader(path);
            info[i].ref = ref;
            if (!item.sample)
                info[i].status = item.ref.sha256.empty() ? "Missing" : "Error";
            else if (item.ref.sha256 != ref.sha256) {
                info[i].status = "Changed";
                info[i].proposed = item.ref;
                item.sample.reset();
            } else
                info[i].status = "Ready";
        }
        std::lock_guard guard(mutex);
        if (closing)
            return false;
        auto& p = project.value;
        for (auto& slot : p.slots)
            slot.sample = 0;
        for (int i = 0; i < 6; ++i)
            if (project.samples[i]) {
                auto id = engine.pool.store(std::move(loaded[i].sample));
                if (!id) {
                    for (auto& slot : p.slots)
                        engine.pool.release(slot.sample);
                    return false;
                }
                p.slots[i].sample = id;
                metadata[id] = std::move(info[i]);
            }
        p.origin.label(project.name);
        errors = {};
        for (int i = 0; i < 6; ++i)
            errors[i] = std::move(loaded[i].error);
        engine.restore(p, live);
        return true;
    });
    recalling = true;
    auto result = restoreJob.get_future();
    wake.notify_all();
    lock.unlock();
    result.wait();
    lock.lock();
    recalling = false;
    return result.get();
}
} // namespace lattice
