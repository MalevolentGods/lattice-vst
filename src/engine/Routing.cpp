#include "engine/Routing.h"
namespace lattice {
bool route(Performance& p, int slot, Send send) {
    if (slot < 0 || slot >= 6)
        return false;
    auto before = p.slots[slot].send;
    p.slots[slot].send = send;
    if (p.valid())
        return true;
    p.slots[slot].send = before;
    return false;
}
std::string warning(const Activity& a) {
    if (a.timingError)
        return "Timing unavailable";
    if (a.backpressure)
        return "MIDI output full";
    if (a.inputLimit)
        return "Input limit";
    if (a.invalidInput)
        return "Invalid control";
    return {};
}
} // namespace lattice
