#include "media/Snapshot.h"
#include <cstring>
#include <fstream>
#include <stdexcept>
extern "C" {
#include <libavformat/avio.h>
#include <libavutil/error.h>
#include <libavutil/mem.h>
#include <libavutil/sha.h>
}

namespace lattice {
std::string utf8(const std::filesystem::path& file) {
    auto text = file.u8string();
    return {reinterpret_cast<const char*>(text.data()), text.size()};
}
namespace {
class Digest {
    std::unique_ptr<AVSHA, decltype(&av_free)> ctx{av_sha_alloc(), av_free};

  public:
    Digest() {
        if (!ctx || av_sha_init(ctx.get(), 256) < 0)
            throw std::runtime_error("Cannot identify file");
    }
    void update(const uint8_t* data, size_t size) { av_sha_update(ctx.get(), data, size); }
    std::string finish() {
        uint8_t bytes[32];
        av_sha_final(ctx.get(), bytes);
        std::string hex;
        for (auto byte : bytes) {
            constexpr char digits[] = "0123456789abcdef";
            hex += digits[byte >> 4];
            hex += digits[byte & 15];
        }
        return hex;
    }
};
} // namespace
std::string hash(std::string_view s) {
    Digest digest;
    digest.update(reinterpret_cast<const uint8_t*>(s.data()), s.size());
    return digest.finish();
}

FileSnapshot::FileSnapshot(const std::filesystem::path& file) {
    auto path = utf8(file);
    if (path.find("://") != std::string::npos || path.starts_with("//") || path.starts_with("\\\\") ||
        path.find('\0') != std::string::npos || !std::filesystem::is_regular_file(file))
        throw std::runtime_error("Choose a local file");
    std::ifstream stream(file, std::ios::binary);
    if (!stream)
        throw std::runtime_error("Cannot read this file");
    Digest digest;
    std::array<uint8_t, 65536> block;
    while (stream.read(reinterpret_cast<char*>(block.data()), block.size()) || stream.gcount()) {
        size_t n = stream.gcount();
        digest.update(block.data(), n);
        if (!spill && memory.size() + n > 1024 * 1024) {
            spill.reset(std::tmpfile());
            if (!spill || std::fwrite(memory.data(), 1, memory.size(), spill.get()) != memory.size())
                throw std::runtime_error("Temporary storage unavailable");
            memory.clear();
        }
        if (!spill)
            memory.insert(memory.end(), block.begin(), block.begin() + n);
        else if (std::fwrite(block.data(), 1, n, spill.get()) != n)
            throw std::runtime_error("Temporary storage full");
        size += n;
    }
    if (!stream.eof() || stream.bad() || size == 0 || seek(this, 0, SEEK_SET) < 0)
        throw std::runtime_error("Empty or unreadable file");
    ref = {utf8(file.filename()), path, digest.finish()};
}
int64_t FileSnapshot::seek(void* context, int64_t offset, int whence) {
    auto& s = *static_cast<FileSnapshot*>(context);
    whence &= ~AVSEEK_FORCE;
    if (whence == AVSEEK_SIZE)
        return s.size;
    if (whence != SEEK_SET && whence != SEEK_CUR && whence != SEEK_END)
        return AVERROR(EINVAL);
    auto base = whence == SEEK_END ? s.size : whence == SEEK_CUR ? s.pos : 0;
    if (offset < -base || offset > s.size - base)
        return AVERROR(EINVAL);
    if (s.spill) {
#ifdef _WIN32
        if (_fseeki64(s.spill.get(), base + offset, SEEK_SET))
            return AVERROR(EIO);
#else
        if (fseeko(s.spill.get(), base + offset, SEEK_SET))
            return AVERROR(EIO);
#endif
    }
    return s.pos = base + offset;
}
int FileSnapshot::read(void* context, uint8_t* out, int length) {
    auto& s = *static_cast<FileSnapshot*>(context);
    int n = int(std::min<int64_t>(length, s.size - s.pos));
    if (n <= 0)
        return AVERROR_EOF;
    if (s.spill) {
        if (std::fread(out, 1, n, s.spill.get()) != size_t(n))
            return AVERROR(EIO);
    } else
        std::memcpy(out, s.memory.data() + s.pos, n);
    s.pos += n;
    return n;
}
} // namespace lattice
