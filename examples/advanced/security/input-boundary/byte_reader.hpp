#pragma once

#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>

namespace meters {

// [snippet:reader]
// Reads untrusted bytes from the front of a buffer. Every read checks
// how much is left first, so no read can go past the end, whatever the
// input says. The bytes must outlive the reader and any span it returns.
//
// The idea: the reader keeps a view of the whole buffer (bytes_) and a
// position (pos_), the index of the next unread byte. Each read hands back
// the bytes at the position and moves the position on. Nothing here throws
// (every function is noexcept): a read that cannot be done returns an empty
// std::optional instead, and the caller decides what that means.
class ByteReader {
public:
    // Keeps a view of the caller's bytes; copies none of them. A span is a
    // pointer and a length kept together, so the reader always knows where
    // the buffer ends. `explicit` stops a span turning into a reader silently.
    explicit ByteReader(std::span<const std::byte> bytes) noexcept : bytes_(bytes) {}

    // How many bytes are still unread. The invariant pos_ <= bytes_.size()
    // means this subtraction can never go below zero and wrap.
    [[nodiscard]] std::size_t remaining() const noexcept { return bytes_.size() - pos_; }

    // The next n bytes, or nullopt, and nothing consumed, if fewer remain.
    // The only function that moves pos_, so this one check guards every read.
    // The span it returns points into the caller's buffer: it is a view, not
    // a copy, and is only valid while that buffer is alive.
    [[nodiscard]] std::optional<std::span<const std::byte>> take(std::size_t n) noexcept {
        // Not "pos_ + n > bytes_.size()": with an n from the input, that
        // sum can wrap around to a small number and pass.
        if (n > remaining()) return std::nullopt;  // refuse before touching anything
        // subspan(pos_, n): a view of n bytes starting at index pos_. Safe,
        // because the check above proved pos_ + n <= bytes_.size().
        const std::span<const std::byte> out = bytes_.subspan(pos_, n);
        pos_ += n;  // consume them; pos_ is still at most bytes_.size()
        return out;
    }

    // One byte as a number from 0 to 255, or nullopt at the end of input.
    // Every read below follows the same three steps: take the bytes, give
    // up if take refused, then turn the bytes into a number.
    [[nodiscard]] std::optional<std::uint8_t> u8() noexcept {
        const auto b = take(1);       // b is an optional span of one byte
        if (!b) return std::nullopt;  // an empty optional converts to false
        // *b opens the optional to get the span; [0] is its only byte.
        // std::to_integer is the explicit way to turn a std::byte into a number.
        return std::to_integer<std::uint8_t>((*b)[0]);
    }

    // Multi-byte numbers are big-endian on the wire, whatever this
    // machine uses, and are put together with shifts, not memcpy.
    // Big-endian means the most significant byte comes first: the bytes
    // 0x01 0x2C give (0x01 << 8) | 0x2C = 0x012C = 300. `<< 8` moves the first
    // byte up into the high half, and `|` drops the second into the low half.
    [[nodiscard]] std::optional<std::uint16_t> u16() noexcept {
        const auto b = take(2);
        if (!b) return std::nullopt;
        // The shifts are done in 32 bits (byte_at returns uint32_t), and the
        // result is at most 0xFFFF, so static_cast to 16 bits loses nothing.
        return static_cast<std::uint16_t>((byte_at(*b, 0) << 8) | byte_at(*b, 1));
    }

    // The same with four bytes: the first lands in the top 8 of the 32 bits.
    [[nodiscard]] std::optional<std::uint32_t> u32() noexcept {
        const auto b = take(4);
        if (!b) return std::nullopt;
        return (byte_at(*b, 0) << 24) | (byte_at(*b, 1) << 16) | (byte_at(*b, 2) << 8) |
               byte_at(*b, 3);
    }

private:
    // Byte i of b as an unsigned 32-bit number, ready to be shifted. Being
    // unsigned and 32 bits wide, it has room for a shift of up to 24 and keeps
    // every result a plain unsigned number, with no sign to worry about.
    // Callers only pass an i that take() has already proved is in range.
    static std::uint32_t byte_at(std::span<const std::byte> b, std::size_t i) noexcept {
        return std::to_integer<std::uint32_t>(b[i]);
    }

    std::span<const std::byte> bytes_;  // the whole input; never changed after construction
    std::size_t pos_ = 0;  // invariant: pos_ <= bytes_.size()
};
// [/snippet:reader]

}  // namespace meters
