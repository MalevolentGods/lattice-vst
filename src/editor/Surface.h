#pragma once
#include "editor/Layout.h"
#include "editor/PresetMenu.h"
#include "editor/Rack.h"
#include "editor/Theme.h"
#include "public.sdk/source/vst/vstguieditor.h"
#include "vst3/Plugin.h"
#include "vstgui/lib/cgraphicspath.h"
#include "vstgui/lib/dragging.h"

namespace lattice::ui {
using namespace VSTGUI;
struct Paint {
    CDrawContext& c;
    void box(CRect, CColor, CColor border = rim, double radius = 9);
    void text(CRect, std::string, CColor color = paper, double size = 14, bool bold = false,
              CHoriTxtAlign align = kLeftText);
    void button(CRect, std::string, bool selected = false);
    void dot(CPoint, double, CColor);
    void line(CPoint, CPoint, CColor, double width = 1);
    void knob(CPoint, double, CColor);
};
class Surface final : public CView, public Lights {
  public:
    plugin::Controller& ctl;
    Layout layout;
    std::function<bool(double)> resize;
    void drawHeader(Paint&);
    void onKeyboardEvent(KeyboardEvent&) override;
    explicit Surface(plugin::Controller&);
    void draw(CDrawContext*) override;
    void onMouseDownEvent(MouseDownEvent&) override;
    void onMouseMoveEvent(MouseMoveEvent&) override;
    void onMouseUpEvent(MouseUpEvent&) override;
    void onMouseCancelEvent(MouseCancelEvent&) override;
    void refresh(bool attach);
    void finish();
    int hover = -1;

  private:
    Menu menu;
    int panelIndex{};
    int keyboardFile = -1;
    std::vector<CRect> panelTargets() const;
    void drawPanelFocus(Paint&);
    bool panelKey(KeyboardEvent&);
    void browseDown(CPoint, bool keyboard);
    int focus{}, selected = -1;
    Assignment assignment{}, previousCC{};
    bool assigned{};
    std::string digits;
    void drawWeave(Paint&);
    void drawFocus(Paint&);
    void drawAssignment(Paint&);
    void openAssignment(int);
    void assignDown(CPoint, bool);
    int target(CPoint);
    CTextEdit* nameField{};
    bool presetDown(CPoint);
    void presetTab(int);
    void drawPresets(Paint&);
    bool settings{};
    int routeSlot = -1, routeField{};
    Send original, candidate;
    struct PendingSend {
        Steinberg::int64 generation{}, request{};
        Send value;
    };
    std::array<PendingSend, 6> pendingSends{};
    Send routeValue(int slot) const;
    void adjustRoute(int delta);
    void commitRoute();
    void adjustAssignment(int field, int delta);
    std::string routeError;
    bool routeDown(CPoint);
    void routeMove(CPoint);
    void routeUp(CPoint);
    void drawSettings(Paint&);
    FileList samples;
    bool browsing{};
    int fileDrag = -1, browseSlot = -1;
    bool relinking{};
    void browse(int slot = -1, bool relink = false);
    void systemPicker(int slot);
    void drawFiles(Paint&);
    int drag{};
    CPoint down;
    double start{};
    uint64_t baseline{};
    void move(CPoint);
    void value(int, double);
    void drawMap(Paint&);
    void drawSlot(Paint&, int);
};
} // namespace lattice::ui
