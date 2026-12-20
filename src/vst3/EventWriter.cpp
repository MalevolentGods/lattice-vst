#include "pluginterfaces/vst/ivstevents.h"
#include "vst3/Plugin.h"
namespace lattice::plugin {
bool send(void* output, Note n) {
    if (!output)
        return false;
    Event e{};
    e.sampleOffset = n.offset;
    e.ppqPosition = n.beat;
    e.type = n.on ? Event::kNoteOnEvent : Event::kNoteOffEvent;
    if (n.on)
        e.noteOn = {int16(n.channel - 1), int16(n.pitch), 0, n.velocity / 127.f, 0, n.id};
    else
        e.noteOff = {int16(n.channel - 1), int16(n.pitch), 0, n.id, 0};
    return static_cast<IEventList*>(output)->addEvent(e) == kResultOk;
}
} // namespace lattice::plugin
