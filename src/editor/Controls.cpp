#include "editor/Entry.h"
#include "editor/Surface.h"
#include "media/Snapshot.h"
#include "presets/FactoryBank.h"
#include "vstgui/lib/controls/ctextedit.h"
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
// Rectangles follow the visible tab order. Activation uses the same handlers
// as pointer input so conflict checks and overwrite confirmation stay shared.
std::vector<CRect> Surface::panelTargets() const {
    std::vector<CRect> items;
    if (assignment.target)
        return {{242, 146, 488, 182},
                {526, 146, 772, 182},
                {242, 223, 395, 260},
                {409, 223, 539, 260},
                {696, 223, 826, 260}};
    if (settings) {
        for (int i = 0; i < 6; ++i)
            for (int j = 0; j < 4; ++j) {
                double x = 441 + j * 145, y = 147 + i * 41;
                items.emplace_back(x, y, x + 130, y + 34);
            }
        items.emplace_back(944, 96, 1031, 132);
    } else if (menu.tab >= 0) {
        if (menu.tab == 2) {
            items = {{184, 207, 704, 245}, {717, 207, 826, 245}, {838, 207, 947, 245}};
        } else {
            size_t count = menu.tab ? menu.entries.size() : factory.size();
            for (size_t i = 0; i < 7 && menu.start + i < count; ++i) {
                double y = 135 + i * 34;
                items.emplace_back(36, y, 1044, y + 34);
            }
            if (menu.start)
                items.emplace_back(730, 96, 832, 128);
            if (menu.start + 7 < count)
                items.emplace_back(842, 96, 940, 128);
        }
        for (int i = 0; i < 3; ++i)
            items.emplace_back(38 + i * 128, 96, 156 + i * 128, 128);
        items.emplace_back(953, 96, 1040, 128);
    } else if (browsing) {
        if (keyboardFile >= 0) {
            for (int i = 0; i < 6; ++i)
                items.emplace_back(slotX(i), slotY(i), slotX(i) + 332, slotY(i) + 143);
            return items;
        }
        for (size_t k = 0; k < 12 && samples.page * 12 + k < samples.files.size(); ++k) {
            double x = 36 + (k / 6) * 504, y = 137 + (k % 6) * 44;
            items.emplace_back(x, y, x + 496, y + 39);
        }
        items.emplace_back(36, 94, 110, 128);
        if (samples.page)
            items.emplace_back(728, 94, 811, 128);
        if ((samples.page + 1) * 12 < samples.files.size())
            items.emplace_back(882, 94, 953, 128);
        items.emplace_back(966, 94, 1044, 128);
    }
    return items;
}

void Surface::drawPanelFocus(Paint& g) {
    auto items = panelTargets();
    if (items.empty())
        return;
    panelIndex = std::min(panelIndex, int(items.size()) - 1);
    const auto& r = items[panelIndex];
    g.line({r.left + 4, r.bottom - 2}, {r.right - 4, r.bottom - 2}, gold, 2);
}

bool Surface::panelKey(KeyboardEvent& e) {
    using K = VirtualKey;
    auto k = e.virt;
    bool shift = e.modifiers.has(ModifierKey::Shift);
    auto items = panelTargets();
    int count = int(items.size());
    panelIndex = std::min(panelIndex, count - 1);
    auto point = items[panelIndex].getCenter();
    int delta = k == K::Up || k == K::Right ? 1 : k == K::Down || k == K::Left ? -1 : 0;
    bool enter = k == K::Enter || k == K::Return || k == K::Space;
    bool assignField = assignment.target && panelIndex < 2;
    bool routeFieldSelected = settings && panelIndex < 24 && panelIndex % 4;
    if (k == K::Tab || (delta && !assignField && !routeFieldSelected)) {
        bool back = k == K::Tab ? shift : k == K::Up || k == K::Left;
        panelIndex = (panelIndex + count + (back ? -1 : 1)) % count;
    } else if (!enter && !delta)
        return false;
    else if (assignment.target) {
        if (assignField && enter)
            panelIndex++;
        else if (assignField)
            adjustAssignment(panelIndex, delta * (shift ? 10 : 1));
        else
            assignDown(point, shift);
    } else if (settings) {
        if (enter && routeFieldSelected)
            panelIndex++;
        else {
            routeDown(point);
            if (routeSlot >= 0) {
                adjustRoute(delta * (shift ? 10 : 1));
                commitRoute();
            }
        }
    } else if (browsing) {
        if (keyboardFile < 0)
            browseDown(point, true);
        else {
            if (!ctl.rack(1, panelIndex, utf8(samples.files[keyboardFile])))
                routeError = "Could not load sample. Try again.";
            keyboardFile = -1;
            panelIndex = 0;
        }
    } else if (nameField && panelIndex == 0) {
        panelIndex = 1;
        getFrame()->setFocusView(nameField);
    } else {
        presetDown(point);
        panelIndex = 0;
    }
    return true;
}

void Surface::onKeyboardEvent(KeyboardEvent& e) {
    using K = VirtualKey;
    if (e.type != EventType::KeyDown || (!e.modifiers.empty() && !e.modifiers.is(ModifierKey::Shift)))
        return;
    auto k = e.virt;
    if (drag || routeSlot >= 0 || fileDrag >= 0)
        return;
    if (k == K::Escape) {
        if (menu.tab >= 0)
            presetTab(-1);
        if (!assignment.target)
            focus = 0;
        assignment = {};
        browsing = settings = false;
        relinkSlot = keyboardFile = -1;
        digits.clear();
        routeError.clear();
    } else if (menu.tab >= 0 || settings || browsing || assignment.target) {
        if (!panelKey(e))
            return;
    } else if (e.character == 'p' || e.character == 'P')
        presetTab(0);
    else if (e.character == 'r' || e.character == 'R') {
        settings = true;
        panelIndex = 0;
    } else if (e.character == 'b' || e.character == 'B') {
        browsing = true;
        relinkSlot = keyboardFile = -1;
        samples.open(samples.folder);
        panelIndex = 0;
    } else if (k == K::Tab) {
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
                auto raw = entryValue(digits);
                if (!raw)
                    return;
                v = (*raw - double(length)) / steps;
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
