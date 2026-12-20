#pragma once
#include "core/Pattern.h"
#include <nlohmann/json.hpp>

namespace lattice::json {
using J = nlohmann::json;
J strict(std::string_view, size_t);
void expect(bool);
std::string text(const J&);
int integer(const J&, int min, int max);
double unit(const J&);
J pattern(const Pattern&);
Pattern pattern(const J&);
} // namespace lattice::json
