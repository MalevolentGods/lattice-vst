#include "presets/FactoryBank.h"
#include "state/Json.h"
#include "state/Library.h"
namespace lattice {
using namespace json;
std::string cleanName(std::string s) {
    auto start = s.find_first_not_of(' ');
    if (start == s.npos)
        return {};
    s = s.substr(start, s.find_last_not_of(' ') - start + 1);
    if (s.size() > 120)
        return {};
    for (size_t i = 0; i < s.size(); ++i) {
        unsigned char c = s[i];
        if (c < 32 || c == 127 || (c == 194 && i + 1 < s.size() && (unsigned char)s[i + 1] < 160))
            return {};
    }
    try {
        auto valid = J(s).dump();
    } catch (...) {
        return {};
    }
    return s;
}
std::string encodePreset(const Preset& p) {
    auto name = cleanName(p.name);
    if (name.empty() || !p.pattern.valid())
        return {};
    return J{{"kind", "lattice.preset"}, {"version", 1}, {"name", name}, {"pattern", pattern(p.pattern)}}
        .dump();
}
bool parsePreset(std::string_view bytes, Preset& result) {
    try {
        const auto j = strict(bytes, 65536);
        expect(j.size() == 4 && j.at("kind") == "lattice.preset" && integer(j.at("version"), 1, 1) == 1);
        auto name = text(j.at("name"));
        expect(name == cleanName(name));
        result = Preset{name, pattern(j.at("pattern"))};
        return true;
    } catch (...) {
        return false;
    }
}
bool matchesFactory(std::string_view bytes) {
    try {
        const auto j = strict(bytes, 65536);
        expect(j.is_array() && j.size() == factory.size());
        for (size_t i = 0; i < factory.size(); ++i) {
            auto& x = j.at(i);
            expect(x.size() == 3 && Preset{text(x.at("name")), pattern(x.at("pattern")),
                                           text(x.at("description"))} == factory[i]);
        }
        return true;
    } catch (...) {
        return false;
    }
}
} // namespace lattice
