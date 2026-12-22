#include "engine/Routing.h"
#include "presets/FactoryBank.h"
#include "state/Library.h"
#include "vst3/Plugin.h"
#include <bit>
#include <string>

namespace lattice::plugin {
namespace {
bool number(IAttributeList* a, const char* key, int64& result) {
    return a && a->getInt(key, result) == kResultOk;
}
bool envelope(IMessage* m, std::string_view name) {
    int64 version{};
    return m && m->getMessageID() && name == m->getMessageID() &&
           number(m->getAttributes(), "version", version) && version == 1;
}
std::string field(const char* key, int i) {
    return std::string(key) + std::to_string(i);
}
} // namespace
tresult PLUGIN_API Processor::setActive(TBool state) {
    auto result = AudioEffect::setActive(state);
    if (result == kResultOk) {
        active = state;
        if (!active) {
            engine.interrupt();
            engine.process({.playing = false}, 0, {}, {});
        }
    }
    return result;
}
tresult PLUGIN_API Processor::notify(IMessage* m) {
    bool routing = envelope(m, "lattice.route");
    bool edit = routing || envelope(m, "lattice.edit");
    bool rack = envelope(m, "lattice.rack");
    bool preset = envelope(m, "lattice.preset");
    if (!preset && !edit && !rack && !envelope(m, "lattice.poll"))
        return kResultFalse;
    auto a = m->getAttributes();
    int64 gen{}, id{};
    if (!number(a, "generation", gen) || !number(a, "request", id) || id < 1)
        return kResultFalse;
    auto& coordinator = engine.coordinator;
    Snapshot snapshot;
    auto read = [&](auto& s) { snapshot = s; };
    coordinator.editor(read);
    if (preset) {
        int64 index{}, at = -1, save{};
        if (gen != int64(snapshot.generation) || !number(a, "factory", index) || index < -1 ||
            index >= int64(factory.size()) || (number(a, "frame", at) && at < 0) ||
            (number(a, "save", save) && (save < 0 || save > 1 || index != -1)))
            return kResultFalse;
        Preset p;
        if (index >= 0)
            p = factory[index];
        else {
            const void* data{};
            uint32 size{};
            if (a->getBinary("payload", data, size) != kResultOk || !data || size > 65536 ||
                !parsePreset({static_cast<const char*>(data), size}, p))
                return kResultFalse;
        }
        Origin origin;
        origin.bank = index < 0 ? Bank::user : Bank::factory;
        origin.label(p.name);
        origin.baseline = p.pattern;
        if (!engine.select(origin, gen, id, uint64_t(at), save))
            return kResultFalse;
        if (!active)
            engine.process({.playing = false}, 0, {}, {});
    }
    if (rack) {
        int64 slot{}, action{};
        if (gen != int64(snapshot.generation) || !number(a, "slot", slot) || slot < 0 || slot >= 6 ||
            !number(a, "action", action))
            return kResultFalse;
        if (action == 1 || action == 5 || action == 6) {
            const void* ptr{};
            uint32 size{};
            if (a->getBinary("path", ptr, size) != kResultOk || !ptr || !size || size > 65536)
                return kResultFalse;
            std::string path(static_cast<const char*>(ptr), size);
            if (path.find('\0') != path.npos)
                return kResultFalse;
            if (!(action == 5   ? worker.relink(int(slot), path)
                  : action == 6 ? worker.approve(int(slot), path)
                                : worker.drop(int(slot), {path})))
                return kResultFalse;
        } else if (action == 2)
            engine.preview(int(slot));
        else if (action == 3)
            worker.clear(int(slot));
        else if (action == 7)
            worker.cancel(int(slot));
        else if (action == 4)
            worker.drop(int(slot), {});
        else
            return kResultFalse;
    }
    if (edit) {
        int64 output{}, target{}, channel{}, cc{};
        auto& base = queuedEdits.generation == snapshot.generation && queuedEdits.ack > snapshot.ack
                         ? queuedEdits
                         : snapshot;
        if (gen != int64(snapshot.generation) || id <= int64(base.ack) || !number(a, "output", output) ||
            output < 0 || output > 2)
            return kResultFalse;
        auto value = base.value;
        value.output = Output(output);
        if (routing) {
            int64 slot{}, enabled{}, note{}, velocity{};
            if (!number(a, "slot", slot) || slot < -1 || slot >= 6)
                return kResultFalse;
            if (slot >= 0 &&
                (!number(a, "enabled", enabled) || enabled < 0 || enabled > 1 ||
                 !number(a, "channel", channel) || channel < 1 || channel > 16 ||
                 !number(a, "note", note) || note < 0 || note > 127 ||
                 !number(a, "velocity", velocity) || velocity < 1 || velocity > 127 ||
                 !route(value, int(slot), {bool(enabled), int(channel), int(note), int(velocity)})))
                return kResultFalse;
        } else if (!number(a, "target", target) || target < 0 || target > 66 ||
                   !number(a, "channel", channel) || channel < 0 || channel > 16 ||
                   !number(a, "cc", cc) || cc < 0 || cc > 119)
            return kResultFalse;
        if (target) {
            auto& entries = value.assignments;
            auto pos = std::ranges::find(entries, target, &Assignment::target);
            if (pos == entries.end())
                pos = std::ranges::find(entries, 0, &Assignment::target);
            if (pos == entries.end())
                return kResultFalse;
            *pos = channel ? Assignment{int(target), int(channel), int(cc)} : Assignment{};
        }
        if (!coordinator.submit(value, gen, id, true))
            return kResultFalse;
        queuedEdits = {value, 0, uint64_t(gen), uint64_t(id)};
        if (!active)
            coordinator.consume();
        coordinator.editor(read);
    }
    auto reply = owned(allocateMessage());
    if (!reply)
        return kResultFalse;
    reply->setMessageID("lattice.snapshot");
    auto b = reply->getAttributes();
    if (!b)
        return kResultFalse;
    auto state = worker.state();
    snapshot = state.snapshot;
    Activity activity;
    coordinator.activity.read([&](auto& x) { activity = x; });
    b->setFloat("q", activity.q);
    b->setInt("invalidState", invalidState.load());
    b->setInt("playing", activity.playing);
    b->setInt("timingError", activity.timingError);
    b->setInt("backpressure", activity.backpressure);
    b->setInt("limit", activity.inputLimit);
    b->setInt("invalid", activity.invalidInput);
    for (int i = 0; i < 6; ++i) {
        auto send = snapshot.value.slots[i].send;
        b->setInt(field("enabled", i).c_str(), send.enabled);
        b->setInt(field("sendChannel", i).c_str(), send.channel);
        b->setInt(field("note", i).c_str(), send.note);
        b->setInt(field("velocity", i).c_str(), send.velocity);
        b->setInt(field("paths", i).c_str(), activity.paths[i]);
        b->setInt(field("starts", i).c_str(), activity.starts[i]);
        auto write = [&](const char* key, const std::string& text) {
            if (!text.empty())
                b->setBinary(field(key, i).c_str(), text.data(), uint32(text.size()));
        };
        write("name", state.slots[i].ref.name);
        write("status", state.slots[i].status);
        write("proposed", state.slots[i].proposed.name);
        write("digest", state.slots[i].proposed.sha256);
        write("reference", state.slots[i].ref.path + "|" + state.slots[i].ref.sha256);
        write("error", state.errors[i]);
    }
    b->setInt("version", 1);
    b->setInt("generation", snapshot.generation);
    b->setInt("request", id);
    b->setInt("sequence", snapshot.sequence);
    b->setInt("ack", snapshot.ack);
    b->setInt("effective", snapshot.effective);
    b->setInt("accepted", snapshot.accepted);
    b->setInt("acceptedAt", snapshot.acceptedAt);
    b->setInt("switched", snapshot.switched);
    b->setInt("switchedAt", snapshot.switchedAt);
    b->setInt("late", snapshot.late);
    b->setInt("seed", std::bit_cast<int64>(snapshot.value.pattern.seed));
    b->setInt("userBank", snapshot.value.origin.bank == Bank::user);
    b->setInt("edited", snapshot.value.pattern != snapshot.value.origin.baseline);
    b->setBinary("origin", state.name.data(), uint32(state.name.size()));
    if (snapshot.pendingPreset)
        b->setBinary("pending", snapshot.pendingName.data(),
                     uint32(std::strlen(snapshot.pendingName.data())));
    b->setInt("output", int(snapshot.value.output));
    for (auto p : lattice::parameters)
        b->setFloat(std::to_string(p.id).c_str(), get(snapshot.value, p.id));
    int i = 0;
    for (auto assignment : snapshot.value.assignments) {
        b->setInt(field("target", i).c_str(), assignment.target);
        b->setInt(field("channel", i).c_str(), assignment.channel);
        b->setInt(field("cc", i++).c_str(), assignment.cc);
    }
    return sendMessage(reply);
}
bool Controller::preset(int index, const Preset& p, bool save) {
    auto m = owned(allocateMessage());
    if (!m)
        return false;
    m->setMessageID("lattice.preset");
    auto a = m->getAttributes();
    a->setInt("version", 1);
    a->setInt("generation", generation);
    a->setInt("request", ++nextId);
    a->setInt("factory", index);
    if (index < 0) {
        auto bytes = encodePreset(p);
        if (bytes.empty())
            return false;
        a->setBinary("payload", bytes.data(), uint32(bytes.size()));
        a->setInt("save", save);
    }
    return sendMessage(m) == kResultOk;
}
bool Controller::assign(Assignment entry) {
    auto m = owned(allocateMessage());
    if (!m)
        return false;
    m->setMessageID("lattice.edit");
    auto a = m->getAttributes();
    a->setInt("version", 1);
    a->setInt("request", ++nextId);
    a->setInt("generation", generation);
    a->setInt("output", int(display.output));
    a->setInt("target", entry.target);
    a->setInt("channel", entry.channel);
    a->setInt("cc", entry.cc);
    return sendMessage(m) == kResultOk;
}
bool Controller::routing(Output output, int slot, Send s) {
    auto m = owned(allocateMessage());
    if (!m)
        return false;
    m->setMessageID("lattice.route");
    auto a = m->getAttributes();
    a->setInt("version", 1);
    a->setInt("generation", generation);
    a->setInt("request", ++nextId);
    a->setInt("output", int(output));
    a->setInt("slot", slot);
    a->setInt("enabled", s.enabled);
    a->setInt("channel", s.channel);
    a->setInt("note", s.note);
    a->setInt("velocity", s.velocity);
    return sendMessage(m) == kResultOk;
}
bool Controller::rack(int action, int slot, const std::string& path) {
    auto msg = owned(allocateMessage());
    if (!msg)
        return false;
    msg->setMessageID("lattice.rack");
    auto a = msg->getAttributes();
    a->setInt("version", 1);
    a->setInt("generation", generation);
    a->setInt("request", ++nextId);
    a->setInt("action", action);
    a->setInt("slot", slot);
    if (!path.empty())
        a->setBinary("path", path.data(), uint32(path.size()));
    return sendMessage(msg) == kResultOk;
}
tresult PLUGIN_API Controller::refresh(int64 id) {
    auto msg = owned(allocateMessage());
    if (!msg)
        return kResultFalse;
    msg->setMessageID("lattice.poll");
    auto a = msg->getAttributes();
    a->setInt("version", 1);
    a->setInt("generation", generation);
    a->setInt("request", id);
    return sendMessage(msg);
}
tresult PLUGIN_API Controller::notify(IMessage* m) {
    if (!envelope(m, "lattice.snapshot"))
        return kResultFalse;
    auto a = m->getAttributes();
    int64 gen{}, seq{}, id{}, output{};
    if (!number(a, "generation", gen) || !number(a, "sequence", seq) || !number(a, "request", id) ||
        gen < generation || (gen == generation && (seq < sequence || id < request)))
        return kResultFalse;
    auto next = display;
    if (number(a, "output", output)) {
        if (output < 0 || output > 2)
            return kResultFalse;
        next.output = Output(output);
        int i = 0;
        for (auto& entry : next.assignments) {
            int64 t{}, ch{}, cc{};
            if (!number(a, field("target", i).c_str(), t) || t < 0 || t > 66 ||
                !number(a, field("channel", i).c_str(), ch) || ch < 0 || ch > 16 ||
                !number(a, field("cc", i++).c_str(), cc) || cc < 0 || cc > 119)
                return kResultFalse;
            entry = {int(t), int(ch), int(cc)};
        }
    }
    for (auto p : lattice::parameters) {
        double x{};
        if (a->getFloat(std::to_string(p.id).c_str(), x) == kResultOk) {
            if (!normalized(x))
                return kResultFalse;
            set(next, p.id, x);
        }
    }
    bool sendsChanged = false;
    for (int i = 0; i < 6; ++i) {
        int64 on{}, ch{}, note{}, vel{};
        if (!number(a, field("enabled", i).c_str(), on))
            continue;
        if (on < 0 || on > 1 || !number(a, field("sendChannel", i).c_str(), ch) || ch < 1 || ch > 16 ||
            !number(a, field("note", i).c_str(), note) || note < 0 || note > 127 ||
            !number(a, field("velocity", i).c_str(), vel) || vel < 1 || vel > 127)
            return kResultFalse;
        next.slots[i].send = {bool(on), int(ch), int(note), int(vel)};
        sendsChanged |= next.slots[i].send != display.slots[i].send;
    }
    if (!next.valid())
        return kResultFalse;
    bool mapping = next.assignments != display.assignments;
    bool changed = sendsChanged || mapping || next.output != display.output;
    int64 val{};
    bool loaded = false;
    if (number(a, "switched", val)) {
        loaded = val && (switched != val || generation != gen);
        switched = val;
        auto label = [&](const char* key) {
            const void* ptr{};
            uint32 size{};
            if (a->getBinary(key, ptr, size) == kResultOk && ptr && size <= 120)
                return std::string(static_cast<const char*>(ptr), size);
            return std::string{};
        };
        auto name = label("origin");
        changed |= loaded || name != activePreset;
        activePreset = name;
        pendingPreset = label("pending");
        if (number(a, "seed", val))
            next.pattern.seed = std::bit_cast<uint64_t>(val);
        if (number(a, "userBank", val))
            userBank = val;
        if (number(a, "edited", val))
            edited = val;
        if (!edited)
            next.origin.baseline = next.pattern;
    }
    if (number(a, "limit", val))
        activity.inputLimit = val;
    if (number(a, "invalid", val))
        activity.invalidInput = val;
    a->getFloat("q", activity.q);
    if (number(a, "invalidState", val))
        invalidState = val;
    if (number(a, "playing", val))
        activity.playing = val;
    if (number(a, "timingError", val))
        activity.timingError = val;
    if (number(a, "backpressure", val))
        activity.backpressure = val;
    for (int i = 0; i < 6; ++i) {
        if (number(a, field("paths", i).c_str(), val))
            activity.paths[i] = val;
        if (number(a, field("starts", i).c_str(), val))
            activity.starts[i] = val;
        auto read = [&](const char* key) {
            const void* ptr{};
            uint32 size{};
            if (a->getBinary(field(key, i).c_str(), ptr, size) == kResultOk && ptr && size <= 65536)
                return std::string(static_cast<const char*>(ptr), size);
            return std::string{};
        };
        auto name = read("name");
        changed |= name != names[i];
        names[i] = name;
        status[i] = read("status");
        proposed[i] = read("proposed");
        digests[i] = read("digest");
        auto ref = read("reference");
        changed |= ref != references[i] && generation == gen;
        references[i] = std::move(ref);
        errors[i] = read("error");
    }
    nextId = std::max(nextId, id);
    if (gen != generation || loaded)
        mapEdits = {};
    for (int axis : {11, 12})
        set(next, axis, mapEdits[axis - 11].reconcile(get(display, axis), get(next, axis)));
    display = next;
    generation = gen;
    sequence = seq;
    request = id;
    number(a, "effective", effective);
    number(a, "ack", routeAck);
    for (auto p : lattice::parameters)
        setParamNormalized(p.id, get(display, p.id));
    if (loaded && componentHandler)
        componentHandler->restartComponent(kParamValuesChanged);
    if (mapping && componentHandler)
        componentHandler->restartComponent(kMidiCCAssignmentChanged);
    if (changed)
        setDirty(true);
    return kResultOk;
}
} // namespace lattice::plugin
