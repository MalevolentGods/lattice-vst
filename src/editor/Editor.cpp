#include "editor/Surface.h"
#include "engine/Routing.h"
#include "media/Snapshot.h"
#include "pluginterfaces/gui/iplugviewcontentscalesupport.h"
#include "vstgui/lib/cdropsource.h"
#include "vstgui/lib/cfileselector.h"
#include <cmath>

namespace lattice::ui {
namespace {
struct Drop final : AtomicReferenceCounted, IDropTarget {
    Surface& view;
    explicit Drop(Surface& v) : view(v) {}
    DragOperation onDragEnter(DragEventData d) override { return onDragMove(d); }
    DragOperation onDragMove(DragEventData d) override {
        view.hover = dropSlot(d.pos.x, d.pos.y);
        view.invalid();
        return view.hover >= 0 ? DragOperation::Copy : DragOperation::None;
    }
    void onDragLeave(DragEventData) override {
        view.hover = -1;
        view.invalid();
    }
    bool onDrop(DragEventData d) override {
        int i = dropSlot(d.pos.x, d.pos.y);
        onDragLeave(d);
        if (i < 0 || !d.drag)
            return false;
        if (d.drag->getCount() != 1)
            return view.ctl.rack(4, i);
        const void* buffer{};
        IDataPackage::Type type;
        auto size = d.drag->getData(0, buffer, type);
        if (type != IDataPackage::kFilePath || !buffer || !size || size > 65536)
            return view.ctl.rack(4, i);
        std::string path(static_cast<const char*>(buffer), size);
        if (path.back() == 0)
            path.pop_back();
        return view.ctl.rack(1, i, path);
    }
};
} // namespace
Surface::Surface(plugin::Controller& c) : CView({0, 0, 1080, 760}), ctl(c) {
    setWantsFocus(true);
    setDropTarget(owned(new Drop(*this)));
}
void Surface::refresh(bool attach) {
    ctl.refresh(++ctl.nextId);
    update(ctl.activity, attach || baseline != uint64_t(ctl.generation));
    if (baseline != uint64_t(ctl.generation)) {
        browsing = false;
        fileDrag = keyboardFile = browseSlot = -1;
    }
    baseline = ctl.generation;
    invalid();
}
void Surface::drawSlot(Paint& g, int i) {
    double x = slotX(i), y = slotY(i);
    auto color = colors[i % 3];
    auto& s = ctl.display.slots[i];
    g.box({x, y, x + 332, y + 143}, hover == i ? rim : panel,
          hover == i     ? mint
          : path[i] > .3 ? color
                         : rim);
    g.dot({x + 18, y + 19}, 5, path[i] > .15 ? paper : color);
    g.text({x + 32, y + 5, x + 222, y + 33}, role(i, ctl.display.pattern.mode), color, 14, true);
    g.text({x + 220, y + 5, x + 317, y + 33}, ctl.status[i], soft, 13, false, kRightText);
    g.box({x + 12, y + 36, x + 320, y + 69}, ink, hover == i ? mint : rim, 5);
    g.dot({x + 26, y + 52}, 4, onset[i] > .15 ? mint : rim);
    g.text({x + 38, y + 36, x + 310, y + 69},
           ctl.names[i].empty() ? "Drop or choose a sample" : ctl.names[i], paper);
    if (needsRelink(ctl.status[i])) {
        bool confirm = !ctl.digests[i].empty();
        g.button({x + 12, y + 74, x + 149, y + 104}, confirm ? "Relink original" : "Relink");
        if (confirm) {
            g.button({x + 154, y + 74, x + 268, y + 104}, "Accept change", true);
            g.button({x + 272, y + 74, x + 321, y + 104}, "Cancel");
        } else
            g.button({x + 154, y + 74, x + 238, y + 104}, "Clear");
        g.text({x + 12, y + 105, x + 321, y + 123},
               ctl.errors[i].empty()
                   ? (confirm ? "Use " + ctl.proposed[i] + "?" : "Locate the original sample")
                   : ctl.errors[i],
               gold, 13);
        g.text({x + 12, y + 123, x + 321, y + 142}, "WAV / FLAC / MP3 · Up to 30 seconds", soft, 13);
        return;
    }
    double row = y + (ctl.errors[i].empty() ? 14 : 0);
    g.button({x + 12, row + 76, x + 88, row + 106}, "Preview");
    g.button({x + 94, row + 76, x + 148, row + 106}, "Clear");
    g.button({x + 154, row + 76, x + 209, row + 106}, "Mute", s.mute);
    g.text({x + 220, row + 76, x + 320, row + 106},
           "Level  " + std::to_string(int(s.level * 100 + .5)) + "%", paper, 13, true, kCenterText);
    g.line({x + 225, row + 106}, {x + 315, row + 106}, rim, 3);
    g.line({x + 225, row + 106}, {x + 225 + s.level * 90, row + 106}, color, 3);
    if (!ctl.errors[i].empty()) {
        g.text({x + 12, y + 110, x + 321, y + 126}, ctl.errors[i], gold, 13);
        g.text({x + 12, y + 126, x + 321, y + 142}, "WAV / FLAC / MP3 · Up to 30 seconds", soft, 13);
    }
}
void Surface::browse(int slot, bool relink) {
    browseSlot = slot;
    relinking = relink;
    keyboardFile = fileDrag = -1;
    panelIndex = 0;
    settings = false;
    routeError.clear();
    samples.open(samples.folder);
    browsing = true;
}
void Surface::systemPicker(int slot) {
    auto picker = owned(CNewFileSelector::create(getFrame()));
    if (!picker) {
        routeError = "System picker unavailable. Choose a file here.";
        return;
    }
    picker->setTitle("Choose one sample up to 30 seconds");
    browsing = false;
    picker->run([controller = Steinberg::IPtr<plugin::Controller>(&ctl), gen = ctl.generation,
                 slot](CNewFileSelector* dialog) {
        if (controller->generation == gen && dialog->getNumSelectedFiles() == 1)
            controller->rack(1, slot, dialog->getSelectedFile(0));
    });
}
void Surface::browseDown(CPoint pos, bool keyboard) {
    auto [x, y] = pos;
    panelIndex = 0;
    int item = samples.index(x, y);
    if (item >= 0) {
        if (size_t(item) < samples.directories)
            samples.open(samples.files[item]);
        else if (browseSlot >= 0) {
            if (ctl.rack(relinking ? 5 : 1, browseSlot, utf8(samples.files[item]))) {
                browsing = false;
                routeError.clear();
            } else
                routeError = "Sample slot busy. Try again.";
        } else if (keyboard)
            keyboardFile = item;
        else
            fileDrag = item;
    } else if (y >= 94 && y <= 128) {
        if (x >= 36 && x <= 110)
            samples.open(samples.folder.parent_path());
        if (browseSlot >= 0 && !relinking && x >= 614 && x <= 716)
            systemPicker(browseSlot);
        if (x >= 728 && x <= 811 && samples.page)
            --samples.page;
        if (x >= 882 && x <= 953 && (samples.page + 1) * 12 < samples.files.size())
            ++samples.page;
        if (x >= 966)
            browsing = false;
    }
}
void Surface::drawFiles(Paint& g) {
    g.box({24, 86, 1056, 412}, panel);
    g.button({36, 94, 110, 128}, "Up");
    const bool choosing = browseSlot >= 0 && !relinking;
    g.text({126, 94, choosing ? 606. : 717., 128}, utf8(samples.folder), gold, 15, true);
    if (choosing)
        g.button({614, 94, 716, 128}, "System…");
    g.button({728, 94, 811, 128}, "Previous");
    g.text({817, 94, 873, 128},
           std::to_string(samples.page + 1) + " / " +
               std::to_string(1 + (samples.files.empty() ? 0 : (samples.files.size() - 1) / 12)),
           paper, 13, false, kCenterText);
    g.button({882, 94, 953, 128}, "Next");
    g.button({966, 94, 1044, 128}, "Done", true);
    if (samples.files.empty())
        g.text({48, 190, 1032, 246}, "No files here. Choose Up to browse another folder.", soft, 16,
               false, kCenterText);
    for (int k = 0; k < 12; ++k) {
        auto i = samples.page * 12 + k;
        if (i >= samples.files.size())
            break;
        double x = 36 + (k / 6) * 504, y = 137 + (k % 6) * 44;
        bool dir = i < samples.directories;
        g.box({x, y, x + 496, y + 39}, ink, int(i) == fileDrag ? mint : rim, 6);
        g.text({x + 12, y, x + 80, y + 39},
               dir         ? "Folder"
               : choosing  ? "Load"
               : relinking ? "Relink"
                           : "Drag",
               dir ? gold : mint, 13, true);
        g.text({x + 87, y, x + 482, y + 39}, utf8(samples.files[i].filename()), paper, 15);
    }
}
void Surface::draw(CDrawContext* c) {
    Paint g{*c};
    c->setDrawMode(kAntiAliasing);
    c->setFillColor(ink);
    c->drawRect(getViewSize(), kDrawFilled);
    drawHeader(g);
    if (settings)
        drawSettings(g);
    else if (menu.tab >= 0)
        drawPresets(g);
    else if (browsing)
        drawFiles(g);
    else
        drawMap(g);
    for (int i = 0; i < 6; ++i)
        drawSlot(g, i);
    g.text({24, 726, 758, 755},
           ctl.invalidState ? "Invalid or unsupported project state. Previous settings retained."
           : browsing && keyboardFile >= 0
               ? "Choose a sample slot with Tab or arrows, then Enter to load. Esc cancels."
           : !routeError.empty() ? routeError
           : browsing && browseSlot >= 0
               ? std::string(relinking ? "Relink " : "Choose a sample for ") +
                     role(browseSlot, ctl.display.pattern.mode) + "    /    Done to cancel"
           : settings ? routingHelp
                      : "Drop WAV, FLAC or MP3 up to 30 s   /   Right-click a control for MIDI   /   "
                        "Tab to edit",
           routeError.empty() ? soft : gold, 13);
    g.button({764, 724, 895, 755}, "MIDI settings", settings);
    g.button({904, 724, 1056, 755}, "Browse samples", browsing);
    drawFocus(g);
    if (assignment.target)
        drawAssignment(g);
    drawPanelFocus(g);
    setDirty(false);
}
void Surface::value(int id, double x) {
    x = std::clamp(x, 0., 1.);
    if (id == 11 || id == 12)
        ctl.mapEdits[id - 11].begin();
    set(ctl.display, id, x);
    ctl.setParamNormalized(id, x);
    ctl.performEdit(id, x);
    invalid();
}
void Surface::onMouseDownEvent(MouseDownEvent& e) {
    if (e.buttonState.isLeft() || e.buttonState.isRight()) {
        getFrame()->setFocusView(this);
        panelIndex = 0;
        keyboardFile = -1;
    }
    if (e.buttonState.isRight() && !assignment.target && !settings && !browsing && menu.tab < 0) {
        openAssignment(target(e.mousePosition));
        e.consumed = true;
        return;
    }
    if (!e.buttonState.isLeft())
        return;
    down = e.mousePosition;
    auto [x, y] = down;
    if (assignment.target) {
        assignDown(down, e.modifiers.has(ModifierKey::Shift));
        e.consumed = true;
        return;
    }
    digits.clear();
    focus = 0;
    if (CRect(674, 24, 750, 60).pointInside(down)) {
        bool accepted = resize(layout.scale == 1.5 ? 1 : layout.scale + .25);
        routeError = accepted ? "" : "Host declined resize. Keeping the current scale.";
        invalid();
        e.consumed = true;
        return;
    }
    if (presetDown(down) || routeDown(down)) {
        if (menu.tab >= 0)
            settings = false;
        invalid();
        e.consumed = true;
        return;
    }
    if (CRect(904, 724, 1056, 755).pointInside(down)) {
        settings = false;
        if (browsing)
            browsing = false;
        else
            browse();
        invalid();
        e.consumed = true;
        return;
    }
    if (browsing && y >= 86 && y < 413) {
        browseDown(down, false);
        invalid();
        e.consumed = true;
        return;
    }
    int recovery = dropSlot(x, y);
    if (recovery >= 0 && needsRelink(ctl.status[recovery])) {
        auto dx = x - slotX(recovery), dy = y - slotY(recovery);
        if ((dy >= 74 && dy <= 104 && dx >= 12 && dx < 149) || fileTarget(x, y) == recovery) {
            browse(recovery, true);
        } else if (dy >= 74 && dy <= 104 && dx >= 154 && dx <= 321) {
            auto& stamp = ctl.digests[recovery];
            if (stamp.empty()) {
                if (dx <= 238)
                    ctl.rack(3, recovery);
            } else if (dx >= 272)
                ctl.rack(7, recovery);
            else if (!ctl.rack(6, recovery, stamp))
                routeError = "The candidate changed. Review it again.";
        }
        e.consumed = true;
        invalid();
        return;
    }
    if (int slot = fileTarget(x, y); slot >= 0) {
        browse(slot);
        e.consumed = true;
        invalid();
        return;
    }
    int id = target(down);
    if (CRect(217, 86, 851, 309).pointInside(down)) {
        auto part = selectStrand(x, y, ctl.display.pattern);
        if (part >= 0) {
            selected = part == selected ? -1 : part;
            e.consumed = true;
            invalid();
            return;
        }
        if (ctl.display.pattern.mode == Mode::map)
            id = -1;
    }
    int i = dropSlot(x, y);
    if (i >= 0 && y - slotY(i) >= 76 && y - slotY(i) <= (ctl.errors[i].empty() ? 124 : 110)) {
        double local = x - slotX(i);
        if (local < 90)
            ctl.rack(2, i);
        else if (local < 151)
            ctl.rack(3, i);
        else if (local < 214)
            id = 61 + i;
        else
            id = 51 + i;
        e.consumed = true;
    }
    if (!id)
        return;
    if (id > 0)
        focus = id;
    drag = id;
    e.consumed = true;
    if (id == -1) {
        ctl.beginEdit(11);
        ctl.beginEdit(12);
        move(down);
    } else {
        start = get(ctl.display, id);
        ctl.beginEdit(id);
        if (id == 1 || id == 10 || id == 13 || id >= 61) {
            value(id, 1 - start);
            finish();
        } else if (id >= 51)
            move(down);
    }
}
void Surface::move(CPoint pos) {
    if (drag == -1) {
        auto [x, y] = mapPoint(pos.x, pos.y);
        value(11, x);
        value(12, y);
    } else if (drag >= 51)
        value(drag, (pos.x - slotX(drag - 51) - 225) / 90);
    else if (drag)
        value(drag, start + (down.y - pos.y + pos.x - down.x) / 160);
}
void Surface::onMouseMoveEvent(MouseMoveEvent& e) {
    if (routeSlot >= 0) {
        routeMove(e.mousePosition);
        e.consumed = true;
        return;
    }
    if (fileDrag >= 0) {
        getDropTarget()->onDragMove({nullptr, e.mousePosition, {}});
        e.consumed = true;
    } else if (drag) {
        move(e.mousePosition);
        e.consumed = true;
    } else {
        int i = dropSlot(e.mousePosition.x, e.mousePosition.y);
        setTooltipText(i >= 0 ? ctl.names[i].c_str() : nullptr);
    }
}
void Surface::finish() {
    routeSlot = -1;
    fileDrag = -1;
    hover = -1;
    if (drag == -1) {
        ctl.finishEdit(11);
        ctl.finishEdit(12);
    } else if (drag)
        ctl.finishEdit(drag);
    drag = 0;
}
void Surface::onMouseUpEvent(MouseUpEvent& e) {
    if (routeSlot >= 0) {
        routeUp(e.mousePosition);
        e.consumed = true;
        return;
    }
    if (fileDrag >= 0) {
        auto file = utf8(samples.files[fileDrag]);
        fileDrag = -1;
        auto payload =
            CDropSource::create(file.c_str(), uint32_t(file.size() + 1), IDataPackage::kFilePath);
        getDropTarget()->onDrop({payload, e.mousePosition, {}});
        e.consumed = true;
        return;
    }
    if (drag) {
        finish();
        e.consumed = true;
    }
}
void Surface::onMouseCancelEvent(MouseCancelEvent&) {
    finish();
}

class Editor final : public Steinberg::Vst::VSTGUIEditor,
                     public Steinberg::IPlugViewContentScaleSupport {
    plugin::Controller& owner;
    Surface* surface{};

  public:
    DEFINE_INTERFACES
    DEF_INTERFACE(Steinberg::IPlugViewContentScaleSupport)
    END_DEFINE_INTERFACES(VSTGUIEditor)
    REFCOUNT_METHODS(VSTGUIEditor)
    Layout layout;
    bool negotiating{};
    bool zoom(double z, double dpi) {
        if (negotiating)
            return false;
        bool ok = layout.resize(z, dpi, [&](int w, int h) {
            Steinberg::ViewRect next{0, 0, w, h};
            negotiating = true;
            bool accepted =
                plugFrame ? plugFrame->resizeView(this, &next) == Steinberg::kResultOk : !frame;
            negotiating = false;
            if (!accepted || next.getWidth() != w || next.getHeight() != h)
                return false;
            if (frame && !frame->setZoom(z * dpi))
                return false;
            setRect(next);
            return true;
        });
        if (surface) {
            surface->layout = layout;
            surface->invalid();
        }
        return ok;
    }
    Steinberg::tresult PLUGIN_API setContentScaleFactor(float f) override {
        return zoom(layout.scale, f) ? Steinberg::kResultOk : Steinberg::kResultFalse;
    }
    Steinberg::tresult PLUGIN_API onSize(Steinberg::ViewRect* r) override {
        if (!r)
            return Steinberg::kInvalidArgument;
        return negotiating ||
                       (r->getWidth() == getRect().getWidth() && r->getHeight() == getRect().getHeight())
                   ? Steinberg::kResultOk
                   : Steinberg::kResultFalse;
    }
    explicit Editor(plugin::Controller& c) : VSTGUIEditor(&c), owner(c) {
        setRect({0, 0, 1080, 760});
        setIdleRate(33);
    }
    bool PLUGIN_API open(void* parent, const PlatformType& type) override {
        frame = new CFrame({0, 0, 1080, 760}, this);
        surface = new Surface(owner);
        frame->addView(surface);
        frame->enableTooltips(true);
        if (!frame->open(parent, type)) {
            close();
            return false;
        }
        surface->layout = layout;
        surface->resize = [this](double z) { return zoom(z, layout.display); };
        frame->setZoom(layout.scale * layout.display);
        surface->refresh(true);
        return true;
    }
    CMessageResult notify(CBaseObject* sender, const char* message) override {
        if (surface && message == CVSTGUITimer::kMsgTimer)
            surface->refresh(false);
        return VSTGUIEditor::notify(sender, message);
    }
    Steinberg::tresult PLUGIN_API onFocus(Steinberg::TBool state) override {
        if (!frame)
            return Steinberg::kResultFalse;
        frame->onActivate(state != 0);
        return Steinberg::kResultOk;
    }
    void PLUGIN_API close() override {
        if (surface)
            surface->finish();
        surface = nullptr;
        if (frame) {
            frame->close();
            frame = nullptr;
        }
    }
};
} // namespace lattice::ui
namespace lattice::plugin {
IPlugView* PLUGIN_API Controller::createView(FIDString type) {
    return type && std::string_view(type) == ViewType::kEditor ? new ui::Editor(*this) : nullptr;
}
} // namespace lattice::plugin
