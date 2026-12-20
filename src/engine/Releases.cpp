#include "engine/Engine.h"

namespace lattice {
void Releases::interrupt() {
    for (auto& v : voices)
        if (v.active)
            v.ending = true;
}
bool Releases::render(int offset, Tick tick, Step step, const Performance& p, Writer output) {
    bool enabled = p.output != Output::audio && !p.bypass && tick.valid;
    bool ok = true;
    for (int i = 0; i < 6; ++i) {
        auto& v = voices[i];
        if (!v.active)
            continue;
        auto& send = p.slots[i].send;
        v.ending |= !enabled || !send.enabled || send.note != v.note.pitch ||
                    send.channel != v.note.channel || tick.q + tick.delta * 1e-7 >= v.due ||
                    (step.mask & (1 << i)) != 0;
        if (!v.ending)
            continue;
        Note off = v.note;
        off.offset = offset;
        off.beat = tick.q;
        off.on = false;
        if (output.send && output.send(output.data, off))
            v.active = false;
        else
            ok = false;
    }
    if (!ok || !enabled)
        return ok;
    return start(offset, step, p, output);
}
} // namespace lattice
