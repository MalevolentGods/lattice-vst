#include "editor/Surface.h"
#include "presets/FactoryBank.h"
#include "vstgui/lib/controls/ctextedit.h"
namespace lattice::ui {
void Surface::drawPresets(Paint& g) {
    g.box({24, 86, 1056, 413}, panel);
    const char* labels[] = {"Factory", "User", "Save preset"};
    for (int i = 0; i < 3; ++i)
        g.button({38. + i * 128, 96, 156. + i * 128, 128}, labels[i], menu.tab == i);
    g.button({953, 96, 1040, 128}, "Done");
    if (menu.tab == 1) {
        if (menu.start > 0)
            g.button({730, 96, 832, 128}, "Previous");
        if (menu.start + 7 < menu.entries.size())
            g.button({842, 96, 940, 128}, "Next");
    }
    if (menu.tab == 2) {
        g.text({64, 160, 966, 197},
               "Save just the rhythm and seed. Your samples, mix and routing stay in the project.",
               paper, 16, true);
        g.text({64, 201, 178, 250}, "Preset name", soft);
        g.button({717, 207, 826, 245}, menu.confirmation.empty() ? "Save" : "Replace", true);
        g.button({838, 207, 947, 245}, "Cancel");
        g.text({184, 262, 995, 302}, "Up to 120 UTF-8 bytes. Factory presets stay unchanged.", soft);
    } else {
        auto items = menu.tab ? std::span<const Preset>(menu.entries) : std::span<const Preset>(factory);
        if (items.empty())
            g.text({54, 170, 990, 206}, "No user presets yet. Use Save preset to add a rhythm.", soft,
                   16);
        for (size_t i = menu.start; i < items.size() && i < menu.start + 7; ++i) {
            double y = 135 + 34 * (i - menu.start);
            auto& p = items[i];
            bool active = ctl.activePreset == p.name && ctl.userBank == bool(menu.tab);
            if (active)
                g.box({36, y, 1044, y + 33}, ink, rim, 5);
            g.text({50, y, 282, y + 33}, p.name, active ? mint : paper, 15, true);
            g.text({292, y, 1030, y + 33}, p.description, soft);
        }
    }
    bool empty = std::ranges::all_of(ctl.names, [](auto& n) { return n.empty(); });
    g.text({48, 374, 1034, 409},
           !menu.feedback.empty() ? menu.feedback
           : empty                ? "Drop samples or enable MIDI"
                                  : "Select a pattern to play it with this kit.",
           gold);
}
void Surface::presetTab(int tab) {
    if (nameField) {
        getFrame()->setFocusView(this);
        getFrame()->removeView(nameField);
        nameField = nullptr;
    }
    panelIndex = 0;
    menu.cancel();
    menu.tab = tab;
    menu.start = 0;
    if (tab < 0)
        return;
    settings = false;
    browsing = false;
    menu.entries = Library{}.list(menu.feedback);
    if (tab == 2) {
        auto suggested = ctl.userBank ? ctl.activePreset : ctl.activePreset + " variation";
        nameField = new CTextEdit({184, 207, 704, 245}, nullptr, -1, suggested.c_str());
        nameField->setFont(kNormalFontBig);
        nameField->setFontColor(paper);
        nameField->setBackColor(ink);
        nameField->setFrameColor(mint);
        getFrame()->addView(nameField);
    }
}
bool Surface::presetDown(CPoint pos) {
    auto [x, y] = pos;
    if (CRect(314, 24, 544, 60).pointInside(pos)) {
        presetTab(menu.tab < 0 ? 0 : -1);
        return true;
    }
    if (menu.tab < 0)
        return false;
    if (y < 86 || y >= 413) {
        presetTab(-1);
        return false;
    }
    if (y >= 96 && y < 128) {
        for (int i = 0; i < 3; ++i)
            if (x >= 38 + i * 128 && x < 156 + i * 128) {
                presetTab(i);
                return true;
            }
        if (x >= 953)
            presetTab(-1);
        else if (menu.tab == 1) {
            if (x >= 730 && x <= 832 && menu.start)
                menu.start -= 7;
            if (x >= 842 && x <= 940 && menu.start + 7 < menu.entries.size())
                menu.start += 7;
        }
    } else if (menu.tab == 2) {
        if (y >= 207 && y < 245 && x >= 838 && x <= 947) {
            presetTab(-1);
            return true;
        }
        if (y >= 207 && y < 245 && x >= 717 && x <= 826) {
            getFrame()->setFocusView(this);
            auto name = cleanName(nameField->getText().getString());
            if (name.empty()) {
                menu.cancel();
                menu.feedback = "Enter a name without control characters, up to 120 UTF-8 bytes.";
                return true;
            }
            if (menu.proposed.name != name)
                menu.cancel();
            if (menu.confirmation.empty())
                menu.proposed = {name, ctl.display.pattern};
            auto r = Library{}.save(menu.proposed, menu.confirmation);
            menu.result(r);
            if (r.result == Result::saved) {
                if (ctl.preset(-1, menu.proposed, true))
                    presetTab(-1);
                else
                    menu.feedback = "Saved. Processor busy, reopen the preset to refresh.";
            }
        }
    } else if (y >= 135 && y < 373 && x >= 36 && x < 1044) {
        auto i = menu.start + size_t((y - 135) / 34);
        if (menu.tab == 1 && i >= menu.entries.size())
            return true;
        bool ok = menu.tab ? ctl.preset(-1, menu.entries[i]) : ctl.preset(int(i));
        if (ok)
            presetTab(-1);
        else
            menu.feedback = "Processor busy. Try again.";
    }
    return true;
}
} // namespace lattice::ui
