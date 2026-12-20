#include "engine/Engine.h"

namespace lattice {
void Engine::interrupt() {
    releases.interrupt();
    voices.stopAll(pool);
    scheduler = {};
    transport = {};
    activity.playing = false;
}
void Engine::restore(const Performance& p, bool live) {
    pending = p;
    ready.store(true, std::memory_order_release);
    if (!live)
        acceptRestore();
}
void Engine::acceptRestore() {
    if (!ready.load(std::memory_order_acquire))
        return;
    interrupt();
    controls = {};
    activity = {};
    audition.store(0);
    auto old = coordinator.current.value.slots;
    coordinator.install(pending);
    for (auto& slot : old)
        pool.release(slot.sample);
    ready.store(false, std::memory_order_release);
}
void Engine::process(Context context, int count, std::span<const Queue> input, Writer out, Audio audio) {
    acceptRestore();
    coordinator.consume(frames);
    auto& p = coordinator.current.value;
    std::array<uint64_t, 6> retired{};
    bool changed = false;
    for (int i = 0; i < 6; ++i)
        if (auto handle = pool.take(i)) {
            retired[i] = p.slots[i].sample;
            p.slots[i].sample = handle == SamplePool::clear ? 0 : handle;
            changed = true;
        }
    if (changed) {
        coordinator.commit();
        for (auto id : retired)
            pool.release(id);
    }
    presets.begin(frames, coordinator.current.generation);
    controls.begin(p, input, count);
    auto update = [&](Tick& tick, int i) {
        bool switched = false;
        bool publish = presets.apply(coordinator.current, frames + i, tick, !context.playing, switched);
        if (switched) {
            releases.interrupt();
            scheduler = {};
        }
        controls.apply(p, i);
        if (publish)
            coordinator.commit();
    };
    activity.backpressure = false;
    if (count <= 0) {
        Tick tick{};
        update(tick, 0);
        if (p.bypass || !context.playing)
            interrupt();
    } else {
        int previewIndex = int(audition.exchange(0)) - 1;
        transport.begin(context);
        for (int i = 0; i < count; ++i) {
            auto tick = transport.next();
            update(tick, i);
            if (tick.entry || (activity.playing && !tick.valid) || p.bypass)
                voices.stopAll(pool);
            if (tick.entry || !tick.valid || p.bypass)
                releases.interrupt();
            auto step = scheduler.next(tick, p.pattern, p.bypass);
            activity.playing = tick.valid && !p.bypass;
            activity.timingError = context.playing && !tick.valid;
            if (tick.valid)
                activity.q = tick.q;
            for (int k = 0; k < 6; ++k)
                activity.paths[k] += (step.mask >> k) & 1;
            Stereo value = voices.mix(p, pool, step.mask, i == 0 ? previewIndex : -1, activity.starts);
            if (audio.write)
                audio.write(audio.data, i, value);
            if (!releases.render(i, tick, step, p, out))
                activity.backpressure = true;
        }
        frames += count;
    }
    activity.inputLimit = controls.overflow;
    activity.invalidInput = controls.invalid;
    if (!input.empty())
        coordinator.commit();
    coordinator.activity.publish(activity);
}
} // namespace lattice
