#include "state/Library.h"
#include <chrono>
#include <cstdio>
#ifdef _WIN32
#include <io.h>
#include <windows.h>
#else
#include <unistd.h>
#endif
namespace lattice {
bool install(const std::filesystem::path& path, std::string_view bytes, bool replace) {
    auto temp = path;
    temp += ".tmp-" + std::to_string(std::chrono::steady_clock::now().time_since_epoch().count());
    std::string copy(bytes.size(), '\0');
#ifdef _WIN32
    auto f = _wfopen(temp.c_str(), L"w+bx");
#else
    auto f = fopen(temp.c_str(), "w+bx");
#endif
    if (!f)
        return false;
    bool ok = fwrite(bytes.data(), 1, bytes.size(), f) == bytes.size() && fflush(f) == 0 &&
#ifdef _WIN32
              _commit(_fileno(f)) == 0 &&
#else
              fsync(fileno(f)) == 0 &&
#endif
              fseek(f, 0, SEEK_SET) == 0 && fread(copy.data(), 1, copy.size(), f) == copy.size() &&
              copy == bytes;
    if (fclose(f) != 0)
        ok = false;
#ifdef _WIN32
    if (ok && MoveFileExW(temp.c_str(), path.c_str(),
                          MOVEFILE_WRITE_THROUGH | (replace ? MOVEFILE_REPLACE_EXISTING : 0)))
        return true;
    DeleteFileW(temp.c_str());
    return false;
#else
    if (ok && replace && rename(temp.c_str(), path.c_str()) == 0)
        return true;
    bool created = ok && !replace && link(temp.c_str(), path.c_str()) == 0;
    unlink(temp.c_str());
    return created;
#endif
}
} // namespace lattice
