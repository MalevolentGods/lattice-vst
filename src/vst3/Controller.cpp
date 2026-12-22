#include "pluginterfaces/base/ustring.h"
#include "vst3/Plugin.h"
#include <string>

namespace lattice::plugin {
void Controller::finishEdit(int id) {
    if (id == 11 || id == 12)
        mapEdits[id - 11].release();
    endEdit(id);
}
tresult PLUGIN_API Controller::initialize(FUnknown* host) {
    auto result = EditController::initialize(host);
    if (result != kResultOk)
        return result;
    for (auto p : lattice::parameters)
        for (int midi = 0; midi <= int(!p.bypass); ++midi) {
            String128 name{};
            std::string text = midi ? "MIDI " : "";
            text += p.name;
            UString(name, 128).fromAscii(text.c_str());
            ParamID id = midi ? p.proxy() : p.id;
            if (p.steps == 1) {
                auto* list = new StringListParameter(name, id, nullptr, p.flags(midi));
                list->appendString(p.id == 10   ? STR16("Map")
                                   : p.id == 13 ? STR16("Randomness")
                                                : STR16("Off"));
                list->appendString(p.id == 10   ? STR16("Euclidean")
                                   : p.id == 13 ? STR16("Swing")
                                                : STR16("On"));
                parameters.addParameter(list);
            } else {
                bool length = p.steps == 31;
                double plain = length ? 1 + 31 * get(display, p.id) : 100 * get(display, p.id);
                auto* range =
                    new RangeParameter(name, id, length ? STR16("steps") : STR16("%"), length ? 1 : 0,
                                       length ? 32 : 100, plain, p.steps, p.flags(midi));
                range->setPrecision(length ? 0 : 1);
                parameters.addParameter(range);
            }
        }
    return kResultOk;
}
tresult PLUGIN_API Controller::getMidiControllerAssignment(int32 bus, int16 channel, CtrlNumber cc,
                                                           ParamID& id) {
    for (auto a : display.assignments)
        if (bus == 0 && a.target && a.channel == channel + 1 && a.cc == cc) {
            id = a.target + 1000;
            return kResultTrue;
        }
    return kResultFalse;
}
} // namespace lattice::plugin
