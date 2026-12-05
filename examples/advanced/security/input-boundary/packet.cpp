#include "packet.hpp"

#include "byte_reader.hpp"

#include <algorithm>

namespace meters {

namespace {

constexpr std::size_t reading_bytes = 8;

bool allowed_in_id(std::byte b) noexcept {
    const auto c = std::to_integer<unsigned char>(b);
    return (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '-';
}

}  // namespace

// [snippet:parse]
// Reads the fields in the order the format lists them. Each field is read
// the same way: read it (an empty optional means the input ended, so
// `truncated`), then check its value against the rules, and return the
// matching ParseError at the first problem. Returning a ParseError or a
// Packet works because ParseResult, a std::variant, converts from either.
ParseResult parse_packet(std::span<const std::byte> bytes, const Limits& limits) {
    // Size first: the cheapest check bounds the cost of all the others.
    if (bytes.size() > limits.max_packet_bytes) return ParseError::too_large;
    ByteReader in(bytes);  // from here on, every read goes through the reader

    // The magic number: two fixed bytes that say "this is a meter packet".
    const auto magic = in.take(2);
    if (!magic) return ParseError::truncated;
    // std::byte{'M'} makes a byte from the character, so the two sides of
    // != have the same type; a std::byte cannot be compared with a char.
    if ((*magic)[0] != std::byte{'M'} || (*magic)[1] != std::byte{'R'}) return ParseError::bad_magic;

    const auto version = in.u8();
    if (!version) return ParseError::truncated;
    if (*version != 1) return ParseError::unsupported_version;

    // An allow-list: say what is valid, and reject everything else.
    // A length field, then that many bytes. The length is checked against
    // our own rule (1 to 32) before it is used, and take() still refuses it
    // if the input has fewer bytes than it claims.
    const auto id_length = in.u8();
    if (!id_length) return ParseError::truncated;
    if (*id_length < 1 || *id_length > 32) return ParseError::bad_device_id;
    const auto id = in.take(*id_length);
    if (!id) return ParseError::truncated;
    // std::all_of is true only if allowed_in_id (defined above: a-z, 0-9,
    // or '-') says yes for every byte. id-> reaches the span in the optional.
    if (!std::all_of(id->begin(), id->end(), allowed_in_id)) return ParseError::bad_device_id;

    const auto token_length = in.u8();
    if (!token_length) return ParseError::truncated;
    if (*token_length < 16 || *token_length > 64) return ParseError::bad_token_length;
    const auto token = in.take(*token_length);
    if (!token) return ParseError::truncated;
    // token is still only a view into the input; it is copied into a Secret
    // at the very end, once the whole packet is known to be good.

    // Check the count against the limit before using it in arithmetic
    // or to size anything; after that, count * 8 cannot overflow.
    const auto count = in.u16();
    if (!count) return ParseError::truncated;
    if (*count < 1 || *count > limits.max_readings) return ParseError::bad_reading_count;
    // std::size_t{*count} widens the 16-bit count before multiplying, so
    // the product is computed in std::size_t; with count <= max_readings it
    // is small. reading_bytes is 8: a u32 offset and a u32 value.
    const std::size_t expected = std::size_t{*count} * reading_bytes;
    if (in.remaining() < expected) return ParseError::truncated;
    if (in.remaining() > expected) return ParseError::trailing_bytes;
    // From here, exactly count * 8 bytes are left: every read below succeeds.

    std::vector<Reading> readings;
    readings.reserve(*count);  // one allocation, of at most max_readings entries
    for (std::size_t i = 0; i < *count; ++i) {
        // * opens each optional without checking it. That is safe only
        // because of the exact-length check above; move that check and
        // these become reads of an empty optional, undefined behaviour.
        const std::uint32_t offset = *in.u32();  // the length check above covers these
        // A two's-complement conversion: well defined since C++20.
        // For example 0xFFFFFFD8 on the wire becomes -40.
        const auto value = static_cast<std::int32_t>(*in.u32());
        // ?: picks the rule: the first reading must be at offset 0, and each
        // later one must be strictly after the one before (back() is the
        // last reading kept so far). Strictly, so a repeat is refused too.
        const bool in_order = readings.empty() ? offset == 0 : offset > readings.back().offset_seconds;
        if (!in_order || offset > limits.max_span_seconds) return ParseError::bad_offsets;
        readings.push_back({offset, value});  // builds a Reading from the two values
    }

    // Every check passed: only now are the bytes copied into owned values.
    // reinterpret_cast views the std::byte data as chars for std::string;
    // the allow-list has already made sure every one is a-z, 0-9, or '-'.
    // Secret(*token) copies the token bytes into the Secret, and
    // std::move(readings) hands the vector over without copying it.
    const auto* id_chars = reinterpret_cast<const char*>(id->data());
    return Packet{std::string(id_chars, id->size()), Secret(*token), std::move(readings)};
}
// [/snippet:parse]

std::string_view error_name(ParseError error) noexcept {
    switch (error) {
        case ParseError::too_large: return "too_large";
        case ParseError::truncated: return "truncated";
        case ParseError::bad_magic: return "bad_magic";
        case ParseError::unsupported_version: return "unsupported_version";
        case ParseError::bad_device_id: return "bad_device_id";
        case ParseError::bad_token_length: return "bad_token_length";
        case ParseError::bad_reading_count: return "bad_reading_count";
        case ParseError::bad_offsets: return "bad_offsets";
        case ParseError::trailing_bytes: return "trailing_bytes";
    }
    return "unknown";
}

}  // namespace meters
