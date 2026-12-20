#include "engine/Voices.h"
#include "engine/SamplePool.h"
#include <cmath>
#include <numbers>

namespace lattice {
void Voices::prepare(double hostRate) {
    rate = hostRate;
    if (!kernels.empty())
        return;
    kernels.resize(32 * 128);
    for (int band = 1; band <= 32; ++band)
        for (int phase = 0; phase < 128; ++phase) {
            double cutoff = band / 32.;
            auto& kernel = kernels[(band - 1) * 128 + phase];
            double sum = 0;
            for (int k = 0; k < 16; ++k) {
                double x = (k - 7 - phase / 128.) * std::numbers::pi;
                kernel[k] = (x == 0 ? cutoff : std::sin(x * cutoff) / x) * (.5 + .5 * std::cos(x / 8));
                sum += kernel[k];
            }
            for (auto& v : kernel)
                v /= sum;
        }
}
void Voices::stop(Voice& voice, SamplePool& pool) {
    pool.release(voice.handle);
    voice = {};
}
void Voices::stopAll(SamplePool& pool) {
    for (auto& voice : playing)
        if (voice.handle)
            stop(voice, pool);
}
Stereo Voices::render(Voice& voice, SamplePool& pool, double level) {
    auto& s = *pool.lookup(voice.handle);
    int frame = int(voice.position);
    double ratio = s.rate / rate;
    double fraction = voice.position - frame;
    auto channel = [&](const std::vector<float>& data) {
        if (ratio <= 1 && fraction == 0)
            return double(data[frame]);
        int band = std::max(1, int(32 * std::min(1., 1. / ratio)));
        auto& kernel = kernels[(band - 1) * 128 + int(fraction * 128)];
        double value = 0;
        for (int k = 0; k < 16; ++k)
            value += data[std::clamp(frame + k - 7, 0, int(data.size()) - 1)] * kernel[k];
        return value;
    };
    Stereo value;
    value.left = channel(s.left) * level;
    value.right = s.right.empty() ? value.left : channel(s.right) * level;
    if (voice.fade) {
        double weight = voice.fade-- / 32.;
        value.left = std::lerp(value.left, voice.tail.left, weight);
        value.right = std::lerp(value.right, voice.tail.right, weight);
    }
    voice.last = value;
    voice.position += ratio;
    if (voice.position >= s.left.size())
        stop(voice, pool);
    return value;
}
Stereo Voices::mix(const Performance& p, SamplePool& pool, int mask, int preview,
                   std::array<uint64_t, 6>& starts) {
    Stereo sum;
    for (int i = 0; i < 7; ++i) {
        auto& v = playing[i];
        const bool audition = i == 6;
        int index = audition ? (preview >= 0 ? preview : v.slot) : i;
        const Slot& slot = p.slots[index];
        bool start = audition ? preview >= 0 : (mask & (1 << i));
        if (!slot.sample || p.bypass || (!audition && (slot.mute || p.output == Output::midi))) {
            if (v.handle)
                stop(v, pool);
            continue;
        }
        if (start) {
            auto* sample = pool.lookup(slot.sample);
            bool retrigger = v.handle;
            auto tail = v.last;
            if (retrigger)
                stop(v, pool);
            if (!sample || sample->left.empty() || kernels.empty())
                continue;
            pool.retain(slot.sample);
            v = {slot.sample, 0, index, retrigger ? 32 : 0, {}, tail};
            ++starts[index];
        }
        if (v.handle) {
            auto value = render(v, pool, slot.level);
            sum.left += value.left;
            sum.right += value.right;
        }
    }
    return sum;
}
} // namespace lattice
