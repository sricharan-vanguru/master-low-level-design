#pragma once

// Builds packets for the demo and the tests, including wrong ones: every
// field can be set to a value the parser must reject.

#include "packet.hpp"

#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

namespace meters {

struct PacketSpec {
    std::string magic = "MR";
    std::uint8_t version = 1;
    std::string device_id = "meter-7";
    std::string token = "correct-horse-battery";
    std::optional<std::uint16_t> count;  // default: the number of readings
    std::vector<Reading> readings{{0, 1500}, {900, 1620}, {1800, -40}};
};

inline void put_u8(std::vector<std::byte>& out, unsigned value) {
    out.push_back(static_cast<std::byte>(value & 0xffu));
}

inline void put_u16(std::vector<std::byte>& out, unsigned value) {
    put_u8(out, value >> 8);
    put_u8(out, value);
}

inline void put_u32(std::vector<std::byte>& out, std::uint32_t value) {
    put_u16(out, value >> 16);
    put_u16(out, value & 0xffffu);
}

inline void put_text(std::vector<std::byte>& out, const std::string& text) {
    for (const char c : text) put_u8(out, static_cast<unsigned char>(c));
}

inline std::vector<std::byte> encode(const PacketSpec& spec) {
    std::vector<std::byte> out;
    put_text(out, spec.magic);
    put_u8(out, spec.version);
    put_u8(out, static_cast<unsigned>(spec.device_id.size()));
    put_text(out, spec.device_id);
    put_u8(out, static_cast<unsigned>(spec.token.size()));
    put_text(out, spec.token);
    put_u16(out, spec.count.value_or(static_cast<std::uint16_t>(spec.readings.size())));
    for (const Reading& r : spec.readings) {
        put_u32(out, r.offset_seconds);
        put_u32(out, static_cast<std::uint32_t>(r.value_milli));
    }
    return out;
}

inline std::vector<std::byte> bytes_of(const std::string& text) {
    std::vector<std::byte> out;
    put_text(out, text);
    return out;
}

}  // namespace meters
