#include "media/Snapshot.h"
#include <climits>
#include <cmath>
#include <stdexcept>

#define DR_WAV_NO_STDIO
#define DR_WAV_IMPLEMENTATION
#include <dr_wav.h>
#define DR_FLAC_NO_STDIO
#define DR_FLAC_NO_OGG
#define DR_FLAC_IMPLEMENTATION
#include <dr_flac.h>
#define DR_MP3_NO_STDIO
#define DR_MP3_ONLY_MP3
#define DR_MP3_FLOAT_OUTPUT
#define DR_MP3_IMPLEMENTATION
#include <dr_mp3.h>
#define MA_NO_DEVICE_IO
#define MA_NO_DECODING
#define MA_NO_ENCODING
#define MA_NO_RESOURCE_MANAGER
#define MA_NO_NODE_GRAPH
#define MA_NO_ENGINE
#define MA_NO_THREADING
#define MA_NO_GENERATION
#define MINIAUDIO_IMPLEMENTATION
#include <miniaudio.h>

namespace lattice {
namespace {
void require(bool ok, const char* message = "Damaged or unsupported audio") {
    if (!ok)
        throw std::runtime_error(message);
}

size_t readBytes(void* context, void* data, size_t count) {
    int n =
        FileSnapshot::read(context, static_cast<uint8_t*>(data), int(std::min<size_t>(count, INT_MAX)));
    return size_t(std::max(0, n));
}
template <typename Origin> unsigned seekBytes(void* context, int offset, Origin origin) {
    constexpr int modes[] = {SEEK_SET, SEEK_CUR, SEEK_END};
    return FileSnapshot::seek(context, offset, modes[origin]) >= 0;
}
unsigned tellBytes(void* context, long long* cursor) {
    *cursor = FileSnapshot::seek(context, 0, SEEK_CUR);
    return *cursor >= 0;
}

template <class Decoder, auto close> struct Handle {
    Decoder data{};
    bool opened{};
    ~Handle() {
        if (opened)
            close(&data);
    }
};

struct Converter {
    ma_linear_resampler resampler{};
    bool active{};
    ~Converter() {
        if (active)
            ma_linear_resampler_uninit(&resampler, nullptr);
    }

    template <typename Read> Sample run(unsigned rate, unsigned channels, uint64_t expected, Read read) {
        require(channels == 1 || channels == 2, "Choose mono or stereo audio");
        require(rate > 0 && rate <= INT_MAX);
        require(expected <= 30ULL * rate, "Audio exceeds 30 seconds");
        Sample audio;
        audio.rate = int(std::min(rate, 96000u));
        if (rate > 96000) {
            auto config = ma_linear_resampler_config_init(ma_format_f32, channels, rate, audio.rate);
            config.lpfOrder = 8;
            require(ma_linear_resampler_init(&config, nullptr, &resampler) == MA_SUCCESS);
            active = true;
        }
        constexpr size_t block = 4096;
        std::array<float, block * 2> input, output;
        uint64_t total = 0;
        while (auto count = read(input.data(), block)) {
            total += count;
            require(total <= 30ULL * rate, "Audio exceeds 30 seconds");
            auto finite = [](float x) { return std::isfinite(x); };
            require(std::all_of(input.begin(), input.begin() + count * channels, finite));
            auto* frames = input.data();
            ma_uint64 n = count;
            if (active) {
                ma_uint64 consumed = count;
                n = block;
                require(ma_linear_resampler_process_pcm_frames(&resampler, frames, &consumed,
                                                               output.data(), &n) == MA_SUCCESS &&
                        consumed == count);
                frames = output.data();
                require(std::all_of(frames, frames + n * channels, finite));
            }
            for (size_t i = 0; i < n; ++i) {
                audio.left.push_back(frames[i * channels]);
                if (channels == 2)
                    audio.right.push_back(frames[i * channels + 1]);
            }
        }
        require(!audio.left.empty() && (!expected || total == expected));
        return audio;
    }
};

Sample decodeSnapshot(FileSnapshot& file) {
    uint8_t header[12];
    require(readBytes(&file, header, sizeof(header)) == sizeof(header));
    require(file.seek(&file, 0, SEEK_SET) == 0);
    std::string_view magic(reinterpret_cast<char*>(header), 4);
    if (magic == "RIFF" || magic == "RF64") {
        Handle<drwav, drwav_uninit> wav;
        auto& w = wav.data;
        // Omit tell so the decoder won't silently clamp truncated data to file size.
        wav.opened = drwav_init(&w, readBytes, seekBytes, nullptr, &file, nullptr);
        require(wav.opened);
        auto bits = w.bitsPerSample;
        require((w.translatedFormatTag == DR_WAVE_FORMAT_PCM &&
                 (bits == 8 || bits == 16 || bits == 24 || bits == 32)) ||
                (w.translatedFormatTag == DR_WAVE_FORMAT_IEEE_FLOAT && (bits == 32 || bits == 64)));
        require(w.fmt.blockAlign == w.channels * bits / 8 && w.fmt.blockAlign &&
                w.dataChunkDataSize % w.fmt.blockAlign == 0);
        return Converter{}.run(
            w.sampleRate, w.channels, w.totalPCMFrameCount,
            [&](float* out, size_t n) { return drwav_read_pcm_frames_f32(&w, n, out); });
    }
    if (magic == "fLaC") {
        std::unique_ptr<drflac, decltype(&drflac_close)> f(
            drflac_open(readBytes, seekBytes, tellBytes, &file, nullptr), drflac_close);
        require(bool(f));
        return Converter{}.run(
            f->sampleRate, f->channels, f->totalPCMFrameCount,
            [&](float* out, size_t n) { return drflac_read_pcm_frames_f32(f.get(), n, out); });
    }
    require(magic.starts_with("ID3") || (header[0] == 0xff && (header[1] & 0xe6) == 0xe2));
    Handle<drmp3, drmp3_uninit> mp3;
    auto& m = mp3.data;
    mp3.opened = drmp3_init(&m, readBytes, seekBytes, tellBytes, nullptr, &file, nullptr);
    require(mp3.opened);
    // dr_mp3 already skips encoder delay and padding for tagged streams.
    uint64_t expected = 0;
    if (m.totalPCMFrameCount != DRMP3_UINT64_MAX) {
        uint64_t trim = uint64_t(m.delayInPCMFrames) + m.paddingInPCMFrames;
        require(m.totalPCMFrameCount > trim);
        expected = m.totalPCMFrameCount - trim;
    }
    return Converter{}.run(m.sampleRate, m.channels, expected, [&](float* out, size_t n) {
        auto count = drmp3_read_pcm_frames_f32(&m, n, out);
        require(!count || (m.mp3FrameChannels == m.channels && m.mp3FrameSampleRate == m.sampleRate));
        return count;
    });
}
} // namespace

Loaded decode(const std::filesystem::path& path) {
    Loaded result;
    try {
        FileSnapshot file(path);
        result.ref = file.ref;
        auto audio = decodeSnapshot(file);
        require(!file.failed(), "Cannot read sample snapshot");
        result.sample = std::make_unique<Sample>(std::move(audio));
    } catch (const std::exception& e) {
        result.error = e.what();
    }
    return result;
}
} // namespace lattice
