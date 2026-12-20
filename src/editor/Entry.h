#pragma once
#include <optional>
#include <string_view>

namespace lattice {
inline std::optional<double> entryValue(std::string_view text) {
    // Seven keypad characters fit exactly in an integer before scaling.
    if (text.empty() || text == "." || text.size() > 7)
        return {};
    int value = 0, scale = 1;
    bool fractional = false;
    for (char c : text) {
        if (c == '.' && !fractional) {
            fractional = true;
            continue;
        }
        if (c < '0' || c > '9')
            return {};
        value = value * 10 + (c - '0');
        if (fractional)
            scale *= 10;
    }
    return double(value) / scale;
}
} // namespace lattice
