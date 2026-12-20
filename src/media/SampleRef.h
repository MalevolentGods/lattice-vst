#pragma once
#include "engine/Voices.h"
#include <filesystem>
#include <memory>
#include <string>
namespace lattice {
struct SampleRef {
    std::string name, path, sha256;
    bool operator==(const SampleRef&) const = default;
};
struct Loaded {
    SampleRef ref;
    std::unique_ptr<Sample> sample;
    std::string error;
};
inline std::filesystem::path nativePath(std::string_view text) {
    std::u8string path(text.begin(), text.end());
    return std::filesystem::path(path);
}
Loaded decode(const std::filesystem::path&);
} // namespace lattice
