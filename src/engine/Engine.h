#pragma once
#include "core/ControlOrder.h"
#include "core/PresetSwitch.h"
#include "core/Scheduler.h"
#include "engine/Exchange.h"
#include "engine/SamplePool.h"

namespace lattice {
struct Note {
    int offset, channel, pitch, velocity, id;
    bool on;
    double beat;
};
struct Writer {
    void* data{};
    bool (*send)(void*, Note){};
};
class Releases {
    struct Voice {
        Note note{};
        double due{};
        bool active{}, ending{};
    };
    std::array<Voice, 6> voices{};
    int serial{};
    bool start(int, Step, const Performance&, Writer);

  public:
    void interrupt();
    bool render(int, Tick, Step, const Performance&, Writer);
};
struct Engine {
    Coordinator coordinator;
    bool select(Origin origin, uint64_t gen, uint64_t id, uint64_t frame = UINT64_MAX,
                bool save = false) {
        return presets.submit(origin, gen, id, frame, save);
    }
    Activity activity;
    SamplePool pool;
    void prepare(double rate) { voices.prepare(rate); }
    void preview(int i) {
        if (i >= 0 && i < 6)
            audition.store(i + 1);
    }
    void process(Context, int, std::span<const Queue>, Writer, Audio = {});
    void interrupt();
    void restore(const Performance& p, bool live);
    bool restoring() const { return ready.load(); }
    void acceptRestore();

  private:
    PresetSwitch presets;
    Performance pending;
    std::atomic<bool> ready{};
    uint64_t frames{};
    Transport transport;
    Scheduler scheduler;
    Controls controls;
    Releases releases;
    Voices voices;
    std::atomic<unsigned> audition{};
};
} // namespace lattice
