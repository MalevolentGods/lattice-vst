#pragma once
#include "state/Library.h"
namespace lattice {
struct Menu {
    std::string confirmation, feedback;
    Preset proposed;
    std::vector<Preset> entries;
    int tab = -1;
    size_t start{};
    void result(Revision r) {
        auto old = confirmation;
        confirmation.clear();
        if (r.result == Result::confirm) {
            feedback = old.empty() ? "Replace the existing user preset?"
                                   : "The file changed. Replace the new revision?";
            confirmation = r.revision;
        } else if (r.result == Result::error)
            feedback = "Save failed. Check folder permissions and the existing preset.";
        else
            feedback = "Saved";
    }
    void cancel() {
        confirmation.clear();
        feedback.clear();
    }
};
inline std::string caption(std::string name, bool edited, std::string pending) {
    if (!pending.empty())
        return name + " / pending " + pending;
    return name + (edited ? " *" : "");
}
inline std::string caption(const Performance& v, std::string name, bool pending) {
    return caption(name, v.origin.baseline != v.pattern, pending ? "…" : "");
}
} // namespace lattice
