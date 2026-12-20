#include "state/Json.h"
#include <charconv>
#include <iomanip>
#include <set>
#include <sstream>

namespace lattice::json {
void expect(bool ok) {
    if (!ok)
        throw std::invalid_argument("Invalid Lattice document");
}
std::string text(const J& value) {
    auto s = value.get<std::string>();
    expect(!s.empty() && s.find('\0') == s.npos);
    return s;
}
int integer(const J& value, int min, int max) {
    expect(value.is_number_integer() && value >= min && value <= max);
    return value.get<int>();
}
double unit(const J& value) {
    expect(value.is_number() && normalized(value.get<double>()));
    return value.get<double>();
}
J strict(std::string_view bytes, size_t limit) {
    expect(!bytes.empty() && bytes.size() <= limit && !bytes.starts_with("\xef\xbb\xbf") &&
           bytes.find('\0') == bytes.npos);
    using E = J::parse_event_t;
    std::vector<std::set<std::string>> keys;
    return J::parse(bytes, [&](int level, E event, J& value) {
        expect(level <= 16);
        if (event == E::object_start)
            keys.emplace_back();
        if (event == E::key)
            expect(keys.back().insert(text(value)).second);
        if (event == E::object_end)
            keys.pop_back();
        return true;
    });
}
J pattern(const Pattern& p) {
    std::ostringstream seed;
    seed << std::hex << std::setw(16) << std::setfill('0') << p.seed;
    return {{"seed", seed.str()},
            {"mode", p.mode == Mode::map ? "map" : "euclidean"},
            {"map",
             {{"x", p.map.x},
              {"y", p.map.y},
              {"density", p.map.density},
              {"variation", p.map.variation == Variation::swing ? "swing" : "randomness"},
              {"amount", p.map.amount}}},
            {"euclidean", {{"length", p.euclidean.length}, {"density", p.euclidean.density}}}};
}
Pattern pattern(const J& j) {
    Pattern p;
    auto& m = j.at("map");
    auto& e = j.at("euclidean");
    expect(j.size() == 4 && m.size() == 5 && e.size() == 2);
    p.mode = j.at("mode") == "map" ? Mode::map : Mode::euclidean;
    expect(j.at("mode") == "map" || j.at("mode") == "euclidean");
    auto seed = text(j.at("seed"));
    expect(seed.size() == 16 && seed.find_first_not_of("0123456789abcdef") == seed.npos);
    auto result = std::from_chars(seed.data(), seed.data() + 16, p.seed, 16);
    expect(result.ec == std::errc{});
    p.map.x = unit(m.at("x"));
    p.map.y = unit(m.at("y"));
    p.map.amount = unit(m.at("amount"));
    expect(m.at("variation") == "randomness" || m.at("variation") == "swing");
    p.map.variation = m.at("variation") == "swing" ? Variation::swing : Variation::randomness;
    expect(m.at("density").size() == 3 && e.at("density").size() == 3 && e.at("length").size() == 3);
    for (int i = 0; i < 3; ++i) {
        p.map.density[i] = unit(m.at("density").at(i));
        p.euclidean.density[i] = unit(e.at("density").at(i));
        p.euclidean.length[i] = integer(e.at("length").at(i), 1, 32);
    }
    expect(p.valid());
    return p;
}
} // namespace lattice::json
