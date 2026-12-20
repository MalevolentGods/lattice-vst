// Mac test host only. Hold one replacement file open outside the audio thread.
// Does not instrument the callback or modify the staged module.
#include <atomic>
#include <chrono>
#include <cstdio>
#include <cstring>
#include <thread>
static std::atomic<int> state{};
extern "C" int diskState() {
    return state.load();
}
extern "C" void diskHold(bool hold) {
    state.store(hold ? 1 : 0);
}
static FILE* openSlow(const char* name, const char* mode) {
    if (state.load() == 1 && std::strstr(name, "/2-int.wav")) {
        state.store(2);
        while (state.load() == 2)
            std::this_thread::sleep_for(std::chrono::milliseconds(10));
    }
    return fopen(name, mode);
}
__attribute__((used, section("__DATA,__interpose"))) static const struct {
    decltype(&openSlow) replacement;
    decltype(&fopen) original;
} barrier = {openSlow, fopen};
