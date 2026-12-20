#pragma once
#include "media/SampleRef.h"
#include <cstdio>
#include <span>

namespace lattice {
class FileSnapshot {
    std::vector<uint8_t> memory;
    std::unique_ptr<FILE, decltype(&std::fclose)> spill{nullptr, std::fclose};
    int64_t pos{}, size{};

  public:
    bool failed() const { return spill && std::ferror(spill.get()); }
    SampleRef ref;
    explicit FileSnapshot(const std::filesystem::path&);
    static int read(void*, uint8_t*, int);
    static int64_t seek(void*, int64_t, int);
};
std::string utf8(const std::filesystem::path&);
std::string hash(std::string_view);
} // namespace lattice
