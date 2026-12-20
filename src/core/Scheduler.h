#pragma once
#include "core/Pattern.h"
namespace lattice {
struct Context {
    double q{}, tempo{120}, rate{48000};
    int64_t sample{};
    bool playing{true}, loop{};
    double start{}, end{};
    int meter{4};
};
struct Tick {
    bool valid{}, entry{}, loopEntry{};
    double q{}, delta{};
};
struct Transport {
    void begin(Context);
    Tick next();

  private:
    Context context;
    double anchor{}, delta{};
    int64_t elapsed{}, expectedSample{};
    bool running{}, entry{}, crossed{};
    double wrappedFrames{};
    double position() const { return anchor + elapsed * delta; }
    bool wrap();
};
struct Step {
    bool due{};
    int64_t index{};
    int mask{};
    double beat{};
};
struct Scheduler {
    double latched{};
    Step next(Tick, const Pattern&, bool bypass = false);

  private:
    bool active{};
    Mode mode{};
    Variation variation{};
    int64_t pending{};
    double due{}, swing{};
};
bool incoming(Tick&, const Pattern&);
double boundary(Mode, int64_t, double);
} // namespace lattice
