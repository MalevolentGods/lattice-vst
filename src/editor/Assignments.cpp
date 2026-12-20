#include "editor/Surface.h"
namespace lattice::ui {
void Surface::openAssignment(int id) {
    if (!id || id == 1)
        return;
    panelIndex = 0;
    digits.clear();
    assignment = {id, 1, 1};
    for (auto a : ctl.display.assignments)
        if (a.target == id)
            assignment = a;
    previousCC = assignment;
    assigned = ctl.display.mapped(id);
    routeError.clear();
    invalid();
}
void Surface::drawAssignment(Paint& g) {
    g.box({217, 86, 851, 309}, panel, mint);
    g.text({242, 99, 825, 137}, "MIDI  /  " + parameterName(assignment.target), paper, 19, true);
    for (int i = 0; i < 2; ++i) {
        double x = 242 + i * 284;
        g.button({x, 146, x + 42, 182}, "−");
        g.button({x + 204, 146, x + 246, 182}, "+");
        g.text({x + 42, 146, x + 204, 182},
               std::string(i ? "CC  " : "Channel  ") +
                   std::to_string(i ? assignment.cc : assignment.channel),
               gold, 16, true, kCenterText);
    }
    int other = conflict(ctl.display, assignment);
    auto info =
        other ? "In use by " + parameterName(other) + ". Choose another CC or clear that assignment."
        : assigned ? "Current assignment     Ch " + std::to_string(previousCC.channel) + "     CC " +
                         std::to_string(previousCC.cc)
                   : "Unassigned";
    g.text({242, 185, 825, 219}, info, other ? gold : paper);
    g.button({242, 223, 395, 260}, assigned ? "Reassign" : "Assign", !other);
    g.button({409, 223, 539, 260}, "Clear");
    g.button({696, 223, 826, 260}, "Cancel");
    g.text({242, 265, 826, 299}, "Requires host MIDI mapping support. Hold Shift for steps of ten.",
           soft);
}
void Surface::adjustAssignment(int field, int delta) {
    int& value = field ? assignment.cc : assignment.channel;
    value = std::clamp(value + delta, field ? 0 : 1, field ? 119 : 16);
}
void Surface::assignDown(CPoint pos, bool fast) {
    auto [x, y] = pos;
    if (y >= 146 && y < 182) {
        for (int i = 0; i < 2; ++i) {
            auto dx = x - 242 - i * 284;
            int step = dx >= 0 && dx < 42 ? -1 : dx >= 204 && dx < 246 ? 1 : 0;
            if (step)
                adjustAssignment(i, step * (fast ? 10 : 1));
        }
    }
    if (y >= 223 && y < 260) {
        if (x >= 696 && x < 826)
            assignment = {};
        else if ((x >= 242 && x < 395) || (x >= 409 && x < 539)) {
            auto a = assignment;
            if (x >= 409)
                a.channel = a.cc = 0;
            if (a.channel && conflict(ctl.display, a))
                return;
            if (ctl.assign(a)) {
                assignment = {};
                routeError.clear();
            } else
                routeError = "Could not change assignment. Check host support or try again.";
        }
    }
    invalid();
}
} // namespace lattice::ui
