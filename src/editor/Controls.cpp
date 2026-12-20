#include "editor/Surface.h"
#include <charconv>
namespace lattice::ui {
int Surface::target(CPoint pos) {
    for (auto r : controls(ctl.display.pattern.mode))
        if (CRect(r.x, r.y, r.x + r.w, r.y + r.h).pointInside(pos))
            return r.id;
    return 0;
}
void Surface::drawFocus(Paint& g) {
    if (!focus || menu.tab >= 0 || settings || browsing || assignment.target)
        return;
    for (auto r : controls(ctl.display.pattern.mode))
        if (r.id == focus) {
            g.line({r.x + 4, r.y + r.h - 2}, {r.x + r.w - 4, r.y + r.h - 2}, gold, 2);
            if (routeError.empty() && !settings) {
                g.box({23, 725, 758, 756}, ink, ink);
                g.text({28, 725, 752, 756},
                       parameterName(focus) + "    " + digits +
                           "    Arrows or type a value and press Enter    /    M for MIDI",
                       gold, 13);
            }
        }
}
void Surface::onKeyboardEvent(KeyboardEvent& e) {
    using K = VirtualKey;
    if (e.type != EventType::KeyDown || (!e.modifiers.empty() && !e.modifiers.is(ModifierKey::Shift)))
        return;
    auto k = e.virt;
    if (k == K::Escape) {
        if (menu.tab >= 0)
            presetTab(-1);
        assignment = {};
        browsing = false;
        settings = false;
        focus = 0;
        digits.clear();
        routeError.clear();
    } else if (menu.tab >= 0 || settings || browsing || assignment.target)
        return;
    else if (k == K::Tab) {
        auto all = controls(ctl.display.pattern.mode);
        int count = int(all.size());
        int n = int(std::ranges::find(all, focus, &Target::id) - all.begin());
        bool reverse = e.modifiers.has(ModifierKey::Shift);
        focus =
            all[(n == count ? (reverse ? count - 1 : 0) : (n + count + (reverse ? -1 : 1)) % count)].id;
        digits.clear();
        routeError.clear();
        settings = false;
    } else if (!focus)
        return;
    else if ((e.character == 'm' || e.character == 'M') && focus != 1)
        openAssignment(focus);
    else if ((e.character >= '0' && e.character <= '9') || e.character == '.') {
        if (digits.size() < 7)
            digits += char(e.character);
    } else if (k == K::Back && !digits.empty())
        digits.pop_back();
    else {
        bool binary = focus == 1 || focus == 10 || focus == 13 || focus >= 61;
        bool length = focus >= 40 && focus <= 42;
        double v = get(ctl.display, focus);
        double steps = length ? 31 : binary ? 1 : 100;
        if (k == K::Up || k == K::Right)
            v += 1 / steps;
        else if (k == K::Down || k == K::Left)
            v -= 1 / steps;
        else if (k == K::Return || k == K::Enter) {
            if (!digits.empty()) {
                double raw{};
                auto end = digits.data() + digits.size();
                auto result = std::from_chars(digits.data(), end, raw);
                if (result.ec != std::errc{} || result.ptr != end)
                    return;
                v = (raw - double(length)) / steps;
                if (!normalized(v))
                    return;
            } else if (binary)
                v = 1 - v;
            else
                return;
        } else
            return;
        digits.clear();
        ctl.beginEdit(focus);
        value(focus, v);
        ctl.endEdit(focus);
    }
    invalid();
    e.consumed = true;
}
} // namespace lattice::ui
