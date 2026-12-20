#include "editor/Surface.h"
#include "engine/Routing.h"
#include <cmath>
namespace lattice::ui {
void Surface::drawHeader(Paint& g) {
    for (int row = 0; row < 3; ++row)
        for (int k = 0; k < 28; ++k) {
            auto pt = [&](int j) {
                return CPoint(25 + 2 * j, 44 + std::sin(.22 * j + row * 2.094) * 16);
            };
            g.line(pt(k), pt(k + 1), colors[row], 2);
        }
    g.text({97, 10, 295, 52}, "LATTICE", paper, 30, true);
    g.text({98, 46, 334, 70}, "R H Y T H M   S E Q U E N C E R", soft, 13);
    g.button({314, 24, 544, 60},
             "Preset   /   " + caption(ctl.activePreset, ctl.edited, ctl.pendingPreset), menu.tab >= 0);
    g.button({554, 24, 664, 60}, outputs[int(ctl.display.output)], ctl.display.output != Output::audio);
    g.button({674, 24, 750, 60}, std::to_string(int(layout.scale * 100)) + "%");
    auto status = warning(ctl.activity);
    g.text({776, 18, 945, 66}, status.empty() ? (ctl.activity.playing ? "Playing" : "Stopped") : status,
           gold, 15, true, kCenterText);
    g.button({950, 24, 1056, 60}, "Bypass", ctl.display.bypass);
}
} // namespace lattice::ui
