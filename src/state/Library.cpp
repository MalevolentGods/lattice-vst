#include "state/Library.h"
#include "media/Snapshot.h"
#include <fstream>
#ifdef _WIN32
#include <shlobj.h>
#include <windows.h>
#else
#include <sys/file.h>
#include <unistd.h>
#endif
namespace lattice {
namespace fs = std::filesystem;
#ifdef _WIN32
fs::path userDirectory() {
    PWSTR raw = nullptr;
    if (FAILED(SHGetKnownFolderPath(FOLDERID_RoamingAppData, 0, nullptr, &raw)))
        return {};
    fs::path home(raw);
    CoTaskMemFree(raw);
    return home / "Lattice" / "Presets";
}
#endif
namespace {
struct Lock {
#ifdef _WIN32
    HANDLE file;
    explicit Lock(const fs::path& p)
        : file(CreateFileW(p.c_str(), GENERIC_WRITE, 0, nullptr, OPEN_ALWAYS, FILE_ATTRIBUTE_NORMAL,
                           nullptr)) {}
    bool ok() const { return file != INVALID_HANDLE_VALUE; }
    ~Lock() {
        if (ok())
            CloseHandle(file);
    }
#else
    int fd;
    explicit Lock(const fs::path& p) : fd(open(p.c_str(), O_CREAT | O_RDWR | O_NOFOLLOW, 0600)) {}
    bool ok() const { return fd >= 0 && flock(fd, LOCK_EX | LOCK_NB) == 0; }
    ~Lock() {
        if (fd >= 0)
            close(fd);
    }
#endif
};
std::string filename(const Preset& p) {
    return hash(p.name) + ".lattice.json";
}
bool read(const fs::path& file, Preset& p, std::string& revision) {
    if (!fs::is_regular_file(fs::symlink_status(file)))
        return false;
    auto size = fs::file_size(file);
    if (!size || size > 65536)
        return false;
    std::string bytes(size, '\0');
    std::ifstream stream(file, std::ios::binary);
    if (!stream.read(bytes.data(), size) || stream.peek() != EOF || !parsePreset(bytes, p) ||
        filename(p) != file.filename())
        return false;
    revision = hash(bytes);
    return true;
}
} // namespace
Revision Library::save(Preset p, std::string confirmed) const try {
    p.name = cleanName(p.name);
    auto bytes = encodePreset(p);
    if (directory.empty() || bytes.empty())
        return {};
    fs::create_directories(directory);
    Lock lock(directory / ".library.lock");
    if (!lock.ok())
        return {};
    auto file = directory / filename(p);
    bool replace = fs::exists(fs::symlink_status(file));
    if (replace) {
        Preset old;
        std::string revision;
        if (!read(file, old, revision) || old.name != p.name)
            return {};
        if (confirmed != revision)
            return {Result::confirm, revision};
    } else if (!confirmed.empty())
        return {};
    if (!install(file, bytes, replace))
        return {};
    return {Result::saved, hash(bytes)};
} catch (...) {
    return {};
}
std::vector<Preset> Library::list(std::string& error) const {
    error.clear();
    std::vector<Preset> entries;
    try {
        if (directory.empty())
            throw std::runtime_error("profile");
        if (fs::exists(directory))
            for (auto& file : fs::directory_iterator(directory)) {
                if (!utf8(file.path().filename()).ends_with(".lattice.json"))
                    continue;
                Preset p;
                std::string revision;
                if (read(file.path(), p, revision))
                    entries.push_back(std::move(p));
                else
                    error = "Invalid preset. Restore a backup in the Presets folder.";
            }
        std::ranges::sort(entries, {}, &Preset::name);
    } catch (...) {
        error = "Cannot open User presets. Check folder permissions.";
    }
    return entries;
}
} // namespace lattice
