#include "media/Snapshot.h"
#include "media/DefaultKit.h"
#include <cstring>
#include <fstream>
#include <stdexcept>
#ifdef _WIN32
#include <windows.h>

#include <bcrypt.h>
#else
#include <CommonCrypto/CommonDigest.h>
#endif

namespace lattice {
std::string utf8(const std::filesystem::path& file) {
    auto text = file.u8string();
    return {reinterpret_cast<const char*>(text.data()), text.size()};
}
namespace {
class Digest {
#ifdef _WIN32
    BCRYPT_HASH_HANDLE ctx{};

    static void check(NTSTATUS status) {
        if (status < 0)
            throw std::runtime_error("Cannot identify file");
    }

  public:
    Digest() { check(BCryptCreateHash(BCRYPT_SHA256_ALG_HANDLE, &ctx, nullptr, 0, nullptr, 0, 0)); }
    ~Digest() { BCryptDestroyHash(ctx); }
    void update(const uint8_t* data, size_t size) {
        check(BCryptHashData(ctx, const_cast<PUCHAR>(data), static_cast<ULONG>(size), 0));
    }
#else
    CC_SHA256_CTX ctx{};

  public:
    Digest() { CC_SHA256_Init(&ctx); }
    void update(const uint8_t* data, size_t size) {
        CC_SHA256_Update(&ctx, data, static_cast<CC_LONG>(size));
    }
#endif
    Digest(const Digest&) = delete;
    Digest& operator=(const Digest&) = delete;

    std::string finish() {
        uint8_t bytes[32];
#ifdef _WIN32
        check(BCryptFinishHash(ctx, bytes, sizeof(bytes), 0));
#else
        CC_SHA256_Final(bytes, &ctx);
#endif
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
    if (path.starts_with("lattice:")) {
        for (const auto& sample : defaultKit) {
            if (sample.path != path)
                continue;
            memory.assign(sample.bytes.begin(), sample.bytes.end());
            size = int64_t(memory.size());
            ref = {std::string(sample.name), path,
                   hash({reinterpret_cast<const char*>(memory.data()), memory.size()})};
            return;
        }
        throw std::runtime_error("Unknown bundled sample");
    }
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
    if (whence != SEEK_SET && whence != SEEK_CUR && whence != SEEK_END)
        return -1;
    auto base = whence == SEEK_END ? s.size : whence == SEEK_CUR ? s.pos : 0;
    if (offset < -base || offset > s.size - base)
        return -1;
    if (s.spill) {
#ifdef _WIN32
        if (_fseeki64(s.spill.get(), base + offset, SEEK_SET))
            return -1;
#else
        if (fseeko(s.spill.get(), base + offset, SEEK_SET))
            return -1;
#endif
    }
    return s.pos = base + offset;
}
int FileSnapshot::read(void* context, uint8_t* out, int length) {
    auto& s = *static_cast<FileSnapshot*>(context);
    int n = int(std::min<int64_t>(length, s.size - s.pos));
    if (n <= 0)
        return 0;
    if (s.spill) {
        if (std::fread(out, 1, n, s.spill.get()) != size_t(n))
            return -1;
    } else
        std::memcpy(out, s.memory.data() + s.pos, n);
    s.pos += n;
    return n;
}
} // namespace lattice
