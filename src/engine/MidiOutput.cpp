#include "engine/Engine.h"
namespace lattice {
bool Releases::start(int offset, Step step, const Performance& p, Writer output) {
    bool ok = true;
    for (int i = 0; i < 6; ++i) {
        auto& send = p.slots[i].send;
        if (!(step.mask & (1 << i)) || !send.enabled)
            continue;
        serial = serial == INT32_MAX ? 1 : serial + 1;
        Note note{offset, send.channel, send.note, send.velocity, serial, true, step.beat};
        if (output.send && output.send(output.data, note))
            voices[i] = {note, step.beat + .125, true, false};
        else
            ok = false;
    }
    return ok;
}
} // namespace lattice
