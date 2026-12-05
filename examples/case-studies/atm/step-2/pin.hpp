#pragma once

#include <string>
#include <string_view>
#include <utility>

namespace atm {

// [snippet:pin]
// What the PIN pad hands to the ATM: the PIN, sealed so that only the
// bank can read it. A real ATM has an encrypting PIN pad, a sealed piece
// of hardware that encrypts the PIN with a key the ATM's software never
// holds. So the ATM's code can forward a PinBlock, but has no way to read
// the PIN in it, and nothing here compares, prints, or stores one.
class PinBlock {
public:
    explicit PinBlock(std::string sealed) : sealed_(std::move(sealed)) {}

    // The sealed bytes, for the message to the bank. Not the PIN.
    [[nodiscard]] const std::string& sealed() const noexcept { return sealed_; }

private:
    std::string sealed_;
};
// [/snippet:pin]

// [snippet:pin-pad]
// A stand-in for the PIN pad and for the bank's side of the key, so the
// demo and the tests can run. The "sealing" is a toy that only hides the
// digits from a casual reader. It is not encryption: do not copy it into
// anything that handles real PINs.
namespace toy {
// Throws std::invalid_argument unless digits is 4 to 6 digits, as the
// pad's keys allow.
[[nodiscard]] PinBlock seal(std::string_view digits, unsigned key);
[[nodiscard]] std::string unseal(const PinBlock& pin, unsigned key);
}  // namespace toy
// [/snippet:pin-pad]

}  // namespace atm
