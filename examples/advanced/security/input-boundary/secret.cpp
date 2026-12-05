#include "secret.hpp"

namespace meters {

// [snippet:secret-impl]
// True if other holds exactly the same bytes, in the same order. Throws
// nothing. Different lengths are refused at once (the length is not hidden).
bool Secret::equals(std::span<const std::byte> other) const noexcept {
    if (other.size() != bytes_.size()) return false;
    // Look at every byte, and decide only at the end. An early return at
    // the first difference would let an attacker who can time many
    // attempts learn the secret one byte at a time.
    // `a ^ b` (exclusive or) has a 1 bit wherever the two bytes differ, so
    // it is zero only for equal bytes. `|=` collects those bits: once any
    // pair differs, difference stays non-zero to the end. For example,
    // 'y' ^ 'z' is 0x79 ^ 0x7A = 0x03, so one wrong byte is enough.
    std::byte difference{0};
    for (std::size_t i = 0; i < bytes_.size(); ++i) difference |= bytes_[i] ^ other[i];
    return difference == std::byte{0};  // zero means no byte differed
}

// Sets every byte to zero. The vector keeps its size; only the values
// change. Called by the destructor and by move assignment.
void Secret::wipe() noexcept {
    // Writes through a volatile pointer, which the compiler may not
    // remove as it may remove writes to memory that is about to be freed.
    volatile std::byte* p = bytes_.data();
    for (std::size_t i = 0; i < bytes_.size(); ++i) p[i] = std::byte{0};
}
// [/snippet:secret-impl]

}  // namespace meters
