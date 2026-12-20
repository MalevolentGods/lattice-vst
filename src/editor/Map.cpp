#include "editor/Surface.h"
#include <cmath>
#include <numbers>
namespace lattice::ui {
void Paint::box(CRect r, CColor fill, CColor border, double radius) {
    auto path = owned(c.createRoundRectGraphicsPath(r, radius));
    c.setFillColor(fill);
    c.setFrameColor(border);
    c.setLineWidth(1);
    c.drawGraphicsPath(path);
    c.drawGraphicsPath(path, CDrawContext::kPathStroked);
}
void Paint::text(CRect r, std::string t, CColor color, double size, bool bold, CHoriTxtAlign align) {
    c.setFont(kNormalFont, size, bold ? kBoldFace : kNormalFace);
    c.setFontColor(color);
    if (c.getStringWidth(t.c_str()) > r.getWidth()) {
        do {
            auto index = t.size() - 1;
            while (index && (t[index] & 0xc0) == 0x80)
                --index;
            t.resize(index);
        } while (!t.empty() && c.getStringWidth(t.c_str()) > r.getWidth() - 16);
        t += "…";
    }
    c.drawString(t.c_str(), r, align);
}
void Paint::button(CRect r, std::string label, bool on) {
    box(r, on ? mint : ink, on ? mint : rim, 6);
    text(r, label, on ? ink : paper, 13, true, kCenterText);
}
void Paint::dot(CPoint p, double radius, CColor color) {
    c.setFillColor(color);
    c.drawEllipse({p.x - radius, p.y - radius, p.x + radius, p.y + radius}, kDrawFilled);
}
void Paint::line(CPoint from, CPoint to, CColor color, double width) {
    c.setLineWidth(width);
    c.setFrameColor(color);
    c.drawLine(from, to);
}
void Paint::knob(CPoint p, double amount, CColor accent) {
    auto radial = [&](double value, double distance) {
        double a = (.75 + 1.5 * value) * std::numbers::pi;
        return p + CPoint(std::cos(a), std::sin(a)) * distance;
    };
    for (int i = 0; i <= 10; ++i)
        line(radial(i * .1, 29), radial(i * .1, 32), soft);
    dot(p, 24, ink);
    CRect ring{p.x - 25, p.y - 25, p.x + 25, p.y + 25};
    c.setLineWidth(3);
    c.setFrameColor(rim);
    c.drawArc(ring, 135, 405);
    if (amount > 0) {
        c.setFrameColor(accent);
        c.drawArc(ring, 135, float(135 + 270 * amount));
    }
    line(radial(amount, 7), radial(amount, 20), paper, 3);
}
static std::string percent(double v) {
    return std::to_string(int(v * 100 + .5)) + "%";
}
void Surface::drawMap(Paint& g) {
    auto& p = ctl.display.pattern;
    auto& map = p.map;
    g.box({24, 86, 201, 309}, panel);
    bool isMap = p.mode == Mode::map;
    g.button({37, 94, 188, 126}, isMap ? "Map  /  32 steps" : "Euclidean", true);
    drawWeave(g);
    g.box({867, 86, 1056, 309}, panel);
    if (isMap) {
        for (int i = 0; i < 2; ++i) {
            double y = 166 + i * 87;
            double value = i ? map.y : map.x;
            g.knob({73, y}, value, gold);
            g.text({121, y - 24, 188, y}, i ? "Y axis" : "X axis", soft);
            g.text({121, y, 188, y + 27}, percent(value), paper, 19, true);
        }
        g.text({884, 96, 1040, 126}, "VARIATION", gold, 13, true);
        g.button({883, 133, 1040, 166}, map.variation == Variation::swing ? "Swing" : "Randomness",
                 true);
        g.knob({960, 222}, map.amount, gold);
        g.text({885, 254, 1036, 289}, percent(map.amount), paper, 17, true, kCenterText);
    } else {
        g.text({883, 94, 1040, 126}, "CYCLE POSITION", gold, 13, true);
        for (int i = 0; i < 3; ++i) {
            int n = p.euclidean.length[i];
            int current = cycle(ctl.activity.q, n);
            double y = 157 + i * 57;
            auto color = colors[i];
            for (int k = 0; k < 32; ++k) {
                double a = (.75 + 1.5 * k / 31.) * std::numbers::pi;
                g.dot({65 + 21 * std::cos(a), y + 21 * std::sin(a)}, k < n ? 1.65 : 1.,
                      k < n ? color : rim);
            }
            g.dot({65, y}, 17, ink);
            g.text({44, y - 15, 86, y + 15}, std::to_string(n), paper, 16, true, kCenterText);
            g.text({96, y - 17, 192, y + 17}, "steps", color, 14, true);
            for (int k = 0; k < n; ++k) {
                double a = (-.5 + 2. * k / n) * std::numbers::pi;
                g.dot({907 + 21 * std::cos(a), y + 21 * std::sin(a)}, k == current ? 3.5 : 1.65,
                      k == current ? gold : color);
            }
            g.text({939, y - 18, 1048, y + 18}, std::to_string(current + 1) + " / " + std::to_string(n),
                   color, 18, true, kCenterText);
        }
    }
    for (int i = 0; i < 3; ++i) {
        const char* names[] = {"KICK", "SNARE", "HAT"};
        double x = slotX(i);
        double density = p.mode == Mode::map ? map.density[i] : p.euclidean.density[i];
        g.box({x, 324, x + 332, 413}, panel);
        g.line({x + 16, 342}, {x + 16, 395}, colors[i], 3);
        g.text({x + 32, 339, x + 151, 368}, names[i], colors[i], 18, true);
        g.text({x + 32, 365, x + 151, 395}, selected == i ? "Selected" : "Density",
               selected == i ? colors[i] : soft);
        g.text({x + 155, 342, x + 237, 395}, percent(density), paper, 21, true, kRightText);
        g.knob({x + 283, 369}, density, colors[i]);
    }
}
} // namespace lattice::ui
