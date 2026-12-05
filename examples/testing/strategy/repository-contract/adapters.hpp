#pragma once

// The production clock and code source. They are thin on purpose: all
// the logic is in the service and the rules, where tests can reach it.

#include "service.hpp"

#include <chrono>
#include <random>
#include <string>
#include <string_view>

namespace lockers {

// [snippet:adapters]
// The real clock. now() reads the computer's clock, measures the time
// since its epoch (its fixed starting point), and rounds that down to
// whole minutes with std::chrono::floor, so 10:41:59 counts as 10:41.
class SystemClock final : public Clock {
public:
    [[nodiscard]] Minutes now() const override {
        return std::chrono::floor<Minutes>(std::chrono::system_clock::now().time_since_epoch());
    }
};

// Six characters from 32 that are hard to confuse (no 0/O, no 1/I).
// The standard does not promise that std::random_device is unpredictable;
// a real locker must use a source that is, because the code is all that
// stands between a stranger and the parcel.
class RandomCodes final : public CodeSource {
public:
    // Builds a code one character at a time: six times, pick a random
    // position in the alphabet and append the character found there.
    [[nodiscard]] std::string next() override {
        // The 32 allowed characters, written once for the whole program.
        static constexpr std::string_view alphabet = "ABCDEFGHJKLMNPQRSTUVWXYZ23456789";
        // Turns raw random numbers into positions 0 to 31, each equally
        // likely. Both ends of the range are included, hence size() - 1.
        std::uniform_int_distribution<std::size_t> pick(0, alphabet.size() - 1);
        std::string code;
        for (int i = 0; i < 6; ++i) code += alphabet[pick(device_)];
        return code;
    }

private:
    // The source of raw random numbers. Drawing from it changes its
    // state, which is why next() cannot be const.
    std::random_device device_;
};
// [/snippet:adapters]

}  // namespace lockers
