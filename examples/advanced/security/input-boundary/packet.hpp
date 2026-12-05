#pragma once

// The wire format of a meter's upload, and the parser that turns
// untrusted bytes into a Packet or says why it cannot.
//
//   2 bytes   magic "MR"
//   1 byte    version, 1
//   1 byte    device ID length, then the ID: 1-32 of [a-z0-9-]
//   1 byte    token length, then the token: 16-64 bytes
//   2 bytes   reading count, 1 to Limits::max_readings
//   8 bytes   per reading: offset in seconds (u32), value in thousandths (i32)
//
// Numbers are big-endian. Nothing may follow the last reading.

#include "secret.hpp"

#include <cstddef>
#include <cstdint>
#include <span>
#include <string>
#include <string_view>
#include <variant>
#include <vector>

namespace meters {

// [snippet:packet]
// Every limit an attacker could otherwise choose for us. Plain values with
// defaults, so Limits{} is the normal configuration and a test can change
// one field. The parser reads them; it never trusts a size from the packet
// without comparing it with one of these first.
struct Limits {
    std::size_t max_packet_bytes = 1024;  // checked before anything is read
    std::size_t max_readings = 100;       // bounds the vector the parser builds
    std::uint32_t max_span_seconds = 86'400;  // one packet covers at most a day
};

// One meter reading, after parsing. The value is a whole number of
// thousandths (1500 means 1.5 kWh), so no floating-point rounding is involved.
struct Reading {
    std::uint32_t offset_seconds = 0;  // from the first reading
    std::int32_t value_milli = 0;      // thousandths of a kilowatt-hour
};

// A packet that has passed every check. The parser is the only code that
// makes one from bytes, so code that holds a Packet can rely on its rules.
// It owns its data: a string, a Secret, and a vector, all by value.
struct Packet {
    std::string device_id;  // checked: only [a-z0-9-], so safe to log
    Secret token;           // never logged, never compared with ==
    std::vector<Reading> readings;
};

// Why a packet was refused: one value for each check in parse_packet.
// The gateway logs it for operators but does not tell the sender.
enum class ParseError {
    too_large,
    truncated,
    bad_magic,
    unsupported_version,
    bad_device_id,
    bad_token_length,
    bad_reading_count,
    bad_offsets,
    trailing_bytes,
};

// Either a Packet or the reason there is none, never both and never
// neither. std::variant holds exactly one of the types listed; the caller
// asks which one it holds (std::get_if or std::holds_alternative).
using ParseResult = std::variant<Packet, ParseError>;

// Never reads outside bytes, never allocates more than the limits allow,
// and accepts nothing it does not fully understand.
// In: the raw bytes from the network, and the limits to apply. Out: a
// Packet, or the first ParseError found. Bad input is an expected outcome
// here, so it is returned, not thrown; only a failed allocation could throw.
[[nodiscard]] ParseResult parse_packet(std::span<const std::byte> bytes, const Limits& limits);

[[nodiscard]] std::string_view error_name(ParseError error) noexcept;
// [/snippet:packet]

}  // namespace meters
