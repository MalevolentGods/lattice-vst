#pragma once
#include "core/Pattern.h"
#include "vst3/Identity.h"
#include <string_view>

namespace lattice {
struct Send {
    bool enabled{true};
    int channel{10}, note{}, velocity{100};
    bool operator==(const Send&) const = default;
};
struct Slot {
    int id{};
    uint64_t sample{}; // Immutable metadata handle, zero denotes an empty slot.
    double level{.5};
    bool mute{};
    Send send;
    bool operator==(const Slot&) const = default;
};
struct Assignment {
    int target{}, channel{}, cc{};
    bool operator==(const Assignment&) const = default;
};
enum class Output { audio, midi, both };
enum class Bank { none, factory, user };
struct Origin {
    Bank bank{Bank::factory};
    std::array<char, 121> name{'I', 'n', 'i', 't'};
    void label(std::string_view value) {
        name = {};
        if (value.size() < name.size())
            std::copy(value.begin(), value.end(), name.begin());
    }
    Pattern baseline;
    bool operator==(const Origin&) const = default;
};
struct Performance {
    Pattern pattern;
    std::array<Slot, 6> slots{};
    Output output{};
    std::array<Assignment, 26> assignments{};
    bool bypass{};
    Origin origin;
    Performance() {
        constexpr int notes[] = {36, 38, 42, 35, 39, 46};
        for (int i = 0; i < 6; ++i) {
            slots[i].id = i + 1;
            slots[i].send.note = notes[i];
        }
    }
    bool operator==(const Performance&) const = default;
    bool mapped(int id) const {
        return id && std::ranges::any_of(assignments, [id](auto a) { return a.target == id; });
    }
    bool valid() const {
        if (!pattern.valid() || output < Output::audio || output > Output::both ||
            origin.bank < Bank::none || origin.bank > Bank::user ||
            (origin.bank != Bank::none &&
             (!origin.name.front() || origin.name.back() || !origin.baseline.valid())))
            return false;
        for (int i = 0; i < 6; ++i) {
            auto& s = slots[i];
            auto a = s.send;
            if (s.id != i + 1 || !normalized(s.level) || a.channel < 1 || a.channel > 16 || a.note < 0 ||
                a.note > 127 || a.velocity < 1 || a.velocity > 127)
                return false;
            for (int j = 0; j < i; ++j) {
                auto b = slots[j].send;
                if (a.enabled && b.enabled && a.channel == b.channel && a.note == b.note)
                    return false;
            }
        }
        for (size_t i = 0; i < assignments.size(); ++i) {
            auto a = assignments[i];
            if (a == Assignment{})
                continue;
            if (a.channel < 1 || a.channel > 16 || a.cc < 0 || a.cc > 119 ||
                !std::ranges::any_of(parameters,
                                     [a](auto p) { return !p.bypass && int(p.id) == a.target; }))
                return false;
            for (size_t j = 0; j < i; ++j) {
                auto b = assignments[j];
                if (a.target == b.target || (a.channel == b.channel && a.cc == b.cc))
                    return false;
            }
        }
        return true;
    }
};
} // namespace lattice
