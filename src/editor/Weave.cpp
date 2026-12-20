#include "editor/Surface.h"
#include <cmath>

namespace lattice::ui {
namespace {
void marker(Paint& g, int part, CPoint v, CColor c, double r) {
    if (part == 0)
        g.dot(v, r, c);
    if (part == 1) {
        g.c.setFillColor(c);
        g.c.drawRect({v.x - r, v.y - r, v.x + r, v.y + r}, kDrawFilled);
    }
    if (part == 2) {
        auto triangle = owned(g.c.createGraphicsPath());
        triangle->beginSubpath(v.x, v.y - r - 1);
        triangle->addLine(v.x - r - 1, v.y + r);
        triangle->addLine(v.x + r + 1, v.y + r);
        triangle->closeSubpath();
        g.c.setFillColor(c);
        g.c.drawGraphicsPath(triangle);
    }
}
} // namespace
void Surface::drawWeave(Paint& g) {
    auto& p = ctl.display.pattern;
    bool map = p.mode == Mode::map;
    g.box({217, 86, 851, 309}, panel);
    for (int i = 0; i <= 16; ++i)
        for (int j = 0; j <= 8; ++j)
            g.dot({242 + i * 36.5, 111 + j * 21.5}, i % 4 == 0 && j % 2 == 0 ? 2.1 : 1.1, rim);
    for (int part = 0; part < 3; ++part) {
        auto tone = [&](double hit, int lane) {
            auto c = colors[part];
            c.alpha =
                uint8_t(std::min(255., (lane ? 95. : 166.) + (selected == part ? 64 : 0) + 110 * hit));
            return c;
        };
        double both = std::max(path[part], path[part + 3]);
        auto style = [part](int x) { return !part || (part == 1 ? x % 22 < 15 : x % 8 < 2); };
        const int split = splitX(part);
        const int weaveEnd = std::min(split, 654);
        for (int lane = -3; lane <= 3; ++lane) {
            auto pos = [&](int x) {
                double t = (x - 247) / 407.;
                double offset =
                    lane * std::sin(3.14159 * t) * std::sin(8.5 * t + part + .12 * lane) * 3.8;
                return CPoint(x, strand(part, x) + offset);
            };
            auto color = tone(both, lane);
            for (int x = 247; x < weaveEnd; x += 2) {
                if (under(part, x) || !style(x))
                    continue;
                g.line(pos(x), pos(std::min(weaveEnd, x + 2)), color, lane ? 1. : 2.3);
            }
        }
        marker(g, part, {247, strand(part, 247)}, colors[part], 5);
        for (int x = weaveEnd; x < split; x += 2)
            if (style(x))
                g.line({double(x), strand(part, x)}, {x + 2., strand(part, x + 2)}, tone(both, 0), 2);
        for (int slot : {part, part + 3}) {
            double y = endpoint(slot);
            auto pos = [&](int x) { return CPoint(x, strand(slot, x)); };
            auto color = tone(path[slot], 0);
            for (int x = split; x < 796; x += 2)
                if (style(x))
                    g.line(pos(x), pos(x + 2), color, 2 + 1.8 * path[slot]);
            marker(g, part, {800, y}, color, 5 + 3 * path[slot]);
            g.text({812, y - 14, 839, y + 14}, std::to_string(slot + 1),
                   path[slot] > .4 ? paper : colors[part], 15, true, kCenterText);
        }
    }
    if (map) {
        CPoint point{242 + 584 * p.map.x, 283 - 172 * p.map.y};
        g.line({point.x, 103}, {point.x, 292}, gold);
        g.line({232, point.y}, {837, point.y}, gold);
        g.dot(point, 13, ink);
        g.dot(point, 9, gold);
        g.dot(point, 4, ink);
        auto swing = p.map.variation == Variation::swing ? p.map.amount : 0;
        int phase = cycle(ctl.activity.q, 16) * 2;
        int base = phase - phase % 4;
        auto at = std::fmod(ctl.activity.q, 4.);
        if (at < 0)
            at += 4;
        phase = base;
        while (phase < base + 3 && boundary(Mode::map, phase + 1, swing) <= at + 1e-9)
            ++phase;
        for (int k = 0; k < 32; ++k) {
            double x = 243 + 18.8 * k;
            g.line({x, 301}, {x, k % 4 ? 297. : 293.}, k == phase ? gold : rim, k == phase ? 9 : 5);
        }
    }
}
} // namespace lattice::ui
