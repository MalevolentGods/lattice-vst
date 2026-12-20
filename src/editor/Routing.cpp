#include "engine/Routing.h"
#include "editor/Surface.h"
#include <cmath>
namespace lattice::ui {
void Surface::drawSettings(Paint& g) {
    g.box({24, 86, 1056, 413}, panel);
    g.text({47, 96, 255, 136}, "MIDI SETTINGS", gold, 16, true);
    g.text({260, 96, 910, 136},
           "Use Both or MIDI only to send notes. Drag channel, note and velocity to edit.", soft);
    g.button({944, 96, 1031, 132}, "Done", true);
    for (int i = 0; i < 6; ++i) {
        double y = 147 + 41 * i;
        auto s = i == routeSlot ? candidate : ctl.display.slots[i].send;
        g.dot({52, y + 17}, 4, colors[i % 3]);
        g.text({66, y, 256, y + 34}, role(i, ctl.display.pattern.mode), colors[i % 3], 14, true);
        g.text({259, y, 424, y + 34}, ctl.names[i].empty() ? "Empty" : ctl.names[i], soft, 13);
        g.button({441, y, 571, y + 34}, s.enabled ? "Send on" : "Send off", s.enabled);
        g.button({586, y, 716, y + 34}, "Channel  " + std::to_string(s.channel));
        g.button({731, y, 861, y + 34}, "Note  " + std::to_string(s.note));
        g.button({876, y, 1006, y + 34}, "Velocity  " + std::to_string(s.velocity));
    }
}
bool Surface::routeDown(CPoint point) {
    if (CRect(554, 24, 664, 60).pointInside(point)) {
        routeError.clear();
        if (!ctl.routing(Output((int(ctl.display.output) + 1) % 3), -1, {}))
            routeError = "Output busy. Try again.";
        return true;
    }
    if (CRect(764, 724, 895, 755).pointInside(point)) {
        settings = !settings;
        browsing = false;
        routeError.clear();
        return true;
    }
    auto [x, y] = point;
    if (!settings || y < 86 || y >= 413)
        return false;
    if (CRect(944, 96, 1031, 132).pointInside(point)) {
        settings = false;
        routeError.clear();
        return true;
    }
    auto [i, field] = sendTarget(settings, x, y);
    if (i < 0)
        return true;
    routeSlot = i;
    routeField = field;
    candidate = original = ctl.display.slots[i].send;
    if (!routeField)
        candidate.enabled = !candidate.enabled;
    routeError.clear();
    return true;
}
void Surface::routeMove(CPoint pos) {
    int delta = int(std::round((down.y - pos.y + pos.x - down.x) / 2));
    if (routeField == 1)
        candidate.channel = std::clamp(original.channel + delta, 1, 16);
    if (routeField == 2)
        candidate.note = std::clamp(original.note + delta, 0, 127);
    if (routeField == 3)
        candidate.velocity = std::clamp(original.velocity + delta, 1, 127);
    invalid();
}
void Surface::routeUp(CPoint pos) {
    routeMove(pos);
    int slot = std::exchange(routeSlot, -1);
    auto copy = ctl.display;
    if (!route(copy, slot, candidate)) {
        for (auto& other : copy.slots)
            if (other.id != slot + 1 && other.send.enabled && other.send.channel == candidate.channel &&
                other.send.note == candidate.note)
                routeError = "Slot " + std::to_string(other.id) +
                             " already sends this note. Change the channel or note.";
    } else if (!ctl.routing(copy.output, slot, candidate))
        routeError = "Route rejected. Check the destination and retry.";
    invalid();
}
} // namespace lattice::ui
