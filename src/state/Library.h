#pragma once
#include "core/Preset.h"
#include <filesystem>
#include <vector>
namespace lattice {
enum class Result { saved, confirm, error };
struct Revision {
    Result result = Result::error;
    std::string revision;
};
std::string encodePreset(const Preset&);
bool parsePreset(std::string_view, Preset&);
bool matchesFactory(std::string_view);
std::string cleanName(std::string);
std::filesystem::path userDirectory();
bool install(const std::filesystem::path&, std::string_view, bool replace);
struct Library {
    std::filesystem::path directory = userDirectory();
    Revision save(Preset, std::string = {}) const;
    std::vector<Preset> list(std::string&) const;
};
} // namespace lattice
