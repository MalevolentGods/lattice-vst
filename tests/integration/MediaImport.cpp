#include "Test.h"
#include "media/SampleRef.h"
#include <cmath>
#include <iostream>
using namespace lattice;
void test() {
    std::filesystem::path root = FIXTURES;
    for (int channels : {1, 2})
        for (auto file : {"int.wav", "float.wav", "tone.flac", "vbr.mp3", "high.wav"}) {
            auto path = root / (std::to_string(channels) + "-" + file);
            CHECK(std::filesystem::is_regular_file(path));
            auto result = decode(path);
            std::cout << path << " " << result.error << "\n";
            CHECK(result.sample && result.ref.sha256.size() == 64 && result.ref.name == path.filename());
            auto& s = *result.sample;
            CHECK(s.rate == (std::string_view(file) == "high.wav" ? 96000 : 48000));
            CHECK(s.right.empty() == (channels == 1));
            CHECK(s.left.size() >= size_t(s.rate / 4) && s.left.size() <= size_t(s.rate / 4 + 2048));
            if (std::string_view(file) == "vbr.mp3")
                CHECK(s.left.size() == 12000);
            int rises = 0;
            for (int i = s.rate / 12; i < s.rate / 6; ++i) {
                CHECK(std::isfinite(s.left[i]));
                rises += s.left[i - 1] <= 0 && s.left[i] > 0;
            }
            CHECK(rises >= 35 && rises <= 38);
        }
    for (auto name : {"1-tone.aac", "2-tone.aac", "1-tone.m4a", "2-tone.m4a", "aac-renamed.mp3"}) {
        auto rejected = decode(root / name);
        CHECK(!rejected.sample && !rejected.error.empty() && rejected.ref.sha256.size() == 64);
    }
    auto odd = decode(root / "odd.wav");
    CHECK(odd.sample && odd.sample->rate == 96000);
    CHECK(odd.sample->left.size() == 24000 && odd.sample->right.size() == 24000);
    CHECK(std::abs(odd.sample->left.back() - .5f) < .001f);
    CHECK(std::abs(odd.sample->right.back() + .25f) < .001f);
    CHECK(decode(root / "1-int.wav").ref.sha256 ==
          "ea6bac4673d504ddc500a885bb4164b414348e4f896c58be28b9678ef1f0b40d");
    auto limit = decode(root / "limit.wav");
    CHECK(limit.sample && limit.sample->left.size() == 1440000);
    for (auto file : {"nan.wav", "short-1-tone.flac", "short-1-vbr.mp3", "long.wav", "fake.wav",
                      "broken.wav", "empty.wav", "surround.wav", "2-alac.m4a"}) {
        CHECK(std::filesystem::is_regular_file(root / file));
        auto rejected = decode(root / file);
        CHECK(!rejected.sample && !rejected.error.empty());
    }
    CHECK(!decode("https://example.org/sample.mp3").sample);
}
