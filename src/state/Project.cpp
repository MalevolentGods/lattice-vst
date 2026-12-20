#include "state/Project.h"
#include "state/Json.h"
#include "state/Library.h"
namespace lattice {
using namespace json;
std::string encode(const Project& project) {
    auto& v = project.value;
    expect(v.valid());
    J slots = J::array(), assignments = J::array(), origin = nullptr;
    for (auto& s : v.slots) {
        auto& r = project.samples[s.id - 1];
        J ref = nullptr;
        if (r)
            ref = {{"path", r->path}, {"name", r->name}, {"sha256", r->sha256}};
        slots.push_back({{"id", s.id},
                         {"level", s.level},
                         {"mute", s.mute},
                         {"sample", ref},
                         {"send",
                          {{"enabled", s.send.enabled},
                           {"channel", s.send.channel},
                           {"note", s.send.note},
                           {"velocity", s.send.velocity}}}});
    }
    for (auto a : v.assignments)
        if (a.target)
            assignments.push_back({{"target", a.target}, {"channel", a.channel}, {"cc", a.cc}});
    if (v.origin.bank != Bank::none)
        origin = {{"bank", v.origin.bank == Bank::factory ? "factory" : "user"},
                  {"name", project.name},
                  {"baseline", pattern(v.origin.baseline)}};
    J performance = {{"pattern", pattern(v.pattern)},
                     {"slots", slots},
                     {"bypass", v.bypass},
                     {"output", v.output == Output::audio  ? "audio"
                                : v.output == Output::midi ? "midi"
                                                           : "both"},
                     {"assignments", assignments},
                     {"origin", origin}};
    auto bytes = J{{"kind", "lattice.project"}, {"version", 1}, {"performance", performance}}.dump();
    expect(bytes.size() <= maxProject);
    return bytes;
}
bool parse(std::string_view bytes, Project& accepted) {
    try {
        auto root = strict(bytes, maxProject);
        expect(root.size() == 3 && root.at("kind") == "lattice.project");
        switch (integer(root.at("version"), 1, INT32_MAX)) {
        case 1:
            break;
        default:
            return false;
        }
        auto& j = root.at("performance");
        expect(j.size() == 6);
        Project candidate;
        auto& v = candidate.value;
        v.pattern = pattern(j.at("pattern"));
        v.bypass = j.at("bypass").get<bool>();
        auto output = text(j.at("output"));
        expect(output == "audio" || output == "midi" || output == "both");
        v.output = output == "audio" ? Output::audio : output == "both" ? Output::both : Output::midi;
        auto& origin = j.at("origin");
        if (origin.is_null())
            v.origin.bank = Bank::none;
        else {
            expect(origin.size() == 3 &&
                   (origin.at("bank") == "user" || origin.at("bank") == "factory"));
            candidate.name = text(origin.at("name"));
            expect(cleanName(candidate.name) == candidate.name);
            v.origin.bank = origin.at("bank") == "factory" ? Bank::factory : Bank::user;
            v.origin.baseline = pattern(origin.at("baseline"));
        }
        auto& assignments = j.at("assignments");
        expect(assignments.is_array() && assignments.size() <= v.assignments.size());
        int index = 0;
        for (auto& a : assignments) {
            expect(a.size() == 3);
            v.assignments[index++] = {integer(a.at("target"), 10, 66), integer(a.at("channel"), 1, 16),
                                      integer(a.at("cc"), 0, 119)};
        }
        auto& slots = j.at("slots");
        expect(slots.is_array() && slots.size() == 6);
        for (int i = 0; i < 6; ++i) {
            auto& row = slots.at(i);
            auto& slot = v.slots[i];
            expect(row.size() == 5);
            integer(row.at("id"), i + 1, i + 1);
            slot.level = unit(row.at("level"));
            slot.mute = row.at("mute").get<bool>();
            auto& send = row.at("send");
            expect(send.size() == 4);
            slot.send = {send.at("enabled").get<bool>(), integer(send.at("channel"), 1, 16),
                         integer(send.at("note"), 0, 127), integer(send.at("velocity"), 1, 127)};
            auto& ref = row.at("sample");
            if (!ref.is_null()) {
                expect(ref.size() == 3);
                auto sha = text(ref.at("sha256"));
                expect(sha.size() == 64 && sha.find_first_not_of("0123456789abcdef") == sha.npos);
                candidate.samples[i] = SampleRef{text(ref.at("name")), text(ref.at("path")), sha};
            }
        }
        expect(v.valid());
        accepted = std::move(candidate);
        return true;
    } catch (const std::exception&) {
        return false;
    }
}
} // namespace lattice
