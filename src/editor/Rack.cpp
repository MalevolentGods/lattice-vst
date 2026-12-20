#include "editor/Rack.h"
namespace lattice {
void FileList::open(std::filesystem::path path) {
    namespace fs = std::filesystem;
    if (path.empty()) {
#ifdef _WIN32
        if (auto home = _wgetenv(L"USERPROFILE"))
            path = fs::path(home) / "Music";
#else
        if (auto home = std::getenv("HOME"))
            path = fs::path(home) / "Music";
#endif
    }
    folder = std::move(path);
    files.clear();
    page = 0;
    std::vector<fs::path> audio;
    std::error_code ec;
    for (fs::directory_iterator it(folder, ec), end; !ec && it != end; it.increment(ec)) {
        auto f = it->path();
        if (f.filename().native().front() == '.' || it->is_symlink(ec))
            continue;
        if (it->is_directory(ec))
            files.push_back(f);
        else if (it->is_regular_file(ec))
            audio.push_back(f);
    }
    std::ranges::sort(files);
    std::ranges::sort(audio);
    directories = files.size();
    files.insert(files.end(), audio.begin(), audio.end());
}
int FileList::index(double x, double y) const {
    if (x < 36 || x >= 1044 || y < 137 || y >= 401)
        return -1;
    auto i = page * 12 + (x >= 540 ? 6 : 0) + size_t((y - 137) / 44);
    return i < files.size() ? int(i) : -1;
}
bool needsRelink(std::string_view status) {
    return status == "Missing" || status == "Changed" || status == "Error";
}
int fileTarget(double x, double y) {
    int i = dropSlot(x, y);
    if (i < 0)
        return -1;
    x -= slotX(i);
    y -= slotY(i);
    return x >= 12 && x < 320 && y >= 36 && y < 69 ? i : -1;
}
std::array<double, 2> mapPoint(double x, double y) {
    return {std::clamp((x - 242) / 584, 0., 1.), std::clamp((283 - y) / 172, 0., 1.)};
}
int dropSlot(double x, double y) {
    for (int i = 0; i < 6; ++i)
        if (x >= slotX(i) && x < slotX(i) + 332 && y >= slotY(i) && y < slotY(i) + 143)
            return i;
    return -1;
}
std::string role(int i, Mode mode) {
    constexpr const char* names[] = {"Kick", "Snare", "Hat"};
    return std::to_string(i + 1) + "   " + names[i % 3] + "  /  " +
           (i < 3               ? "Main"
            : mode == Mode::map ? "Accent"
                                : "Cycle start");
}
} // namespace lattice
